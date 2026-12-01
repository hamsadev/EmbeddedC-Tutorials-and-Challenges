<div dir="rtl">

# ماژول ۱۲: معماری رویدادمحور (`Tagged union`)، لاگر `<stdarg.h>` و پروژه نهایی Firmware (`Superloop + Watchdog`)

## زیر ذره‌بین ۱ میلی‌ثانیه از یک Firmware واقعی: چطور ۱۱ ماژول قبلی به هم وصل میشن؟

تمام قطعه‌های مهندسی رو توی ماژول‌های `01` تا `11` یکی‌یکی ساختیم: از `<stdint.h>` و نقشه حافظه و اتمیسیتی گرفته تا تایمر `1 ms`، `HAL`، کتابخونه‌های `Semi-OOP` و `DriverOps`. حالا وقتشه کل سیستم رو توی یه Firmware واقعی بدون سیستم‌عامل (`Bare-Metal Firmware`) ببندیم!

توی یه سیستم صنعتی واقعی (مثلاً کنترلر دما و کلیدهای یه دستگاه)، هر ثانیه صدها اتفاق مختلف میفته: یه جا دکمه فشرده میشه، جای دیگه تایمر تیک می‌زنه، و یه لحظه بعد سنسور دمای خطرناک گزارش میده. برای چیدن تمیز کل این پازل کنار هم، سه تا قطعه نهایی رو لازم داریم:
1. یه **گذرگاه رویداد (`Event Bus`)** سبک و سریع که بدون زنجیره‌های غول‌پیکر `switch-case` و بدون هدررفت RAM داده‌های مختلف رو برسونه دست Handler خودشون.
2. یه **لاگر پورتابل واقعی (`<stdarg.h>` + `__FILE__`/`__LINE__`)** که موقع دیباگ پیام دقیق بده و توی نسخه نهایی با یه ماکرو صفر بایت Flash/RAM بگیره.
3. یه **معماری `Superloop + Watchdog + EMBEDDED_ASSERT`** که اگه خطای مرگباری پیش اومد، به‌جای `exit()` بی‌معنی توی میکروکنترلر، سخت‌افزار رو ببره توی وضعیت ایمن (`Safe State`) و کنترل‌شده ریست کنه.

---

## ۱. مدیریت رویداد با `Tagged union` و جدول `Function Pointer`ها

### یادآوری و جراحی دقیق `union` در C11
توی ماژول ۰۶ با `Overlay16` آشنا شدیم. توی یه `union` همه فیلدها روی **یه آدرس حافظه مشترک** می‌شینن و سایز کل `union` میشه اندازه بزرگ‌ترین فیلدش (با رعایت تراز).

فکر کنید دستگاه ما سه تا رویداد داره:
- رویداد کلید (`keyId`, `pressed`) ← `2` بایت
- رویداد تایمر (`uptimeMs`) ← `4` بایت
- رویداد هشدار سنسور (`sensorId`, `tempCelsius`) ← `4` بایت

اگه این سه تا رو بذاریم توی یه `struct` معمولی، هر پیام بیهوده جای هر سه تا رو هم‌زمان اشغال می‌کنه؛ اما با گذاشتنشون توی `union EventData` و چسبوندن یه برچسب **`EventType type`** کنارش ([event_bus.h](./examples/event_bus.h))، هم فقط جای بزرگ‌ترین پیام رو می‌گیره و هم همیشه می‌دونیم دقیقاً کدوم عضو الان معتبره (**Tagged Union**):

<div dir="ltr">

```c
typedef enum {
    EVENT_KEY = 0,
    EVENT_TIMER_TICK,
    EVENT_SENSOR_ALERT,
    EVENT_COUNT
} EventType;

typedef union {
    KeyPayload key;       /* فقط وقتی type == EVENT_KEY معتبره */
    TimerPayload timer;   /* فقط وقتی type == EVENT_TIMER_TICK معتبره */
    SensorPayload sensor; /* فقط وقتی type == EVENT_SENSOR_ALERT معتبره */
} EventData;

typedef struct {
    EventType type;       /* Tag مشخص‌کننده عضو فعال */
    EventData data;
} SystemEvent;
```

</div>

<div dir="ltr">

```text
SystemEvent in RAM:
+-------------------+-----------------------------------------+
| type (EventType)  | EventData union (shared memory space!)  |
|                   |  key:    [keyId | pressed]              |
|                   |  timer:  [uptimeMs (4B)]                |
|                   |  sensor: [sensorId | pad | tempCelsius] |
+-------------------+-----------------------------------------+
```

</div>

> **قانون تغییرناپذیر C11 برای `union`:** اگه آخرین بار `ev.data.sensor` رو نوشتید و بعد حواستون نباشه `ev.data.key` رو بخونید، می‌افتید توی **Undefined Behavior**! پس همیشه اول `ev->type` رو چک کنید.

### جایگزینی `switch-case` با `EventDispatcher`
توی [event_bus.c](./examples/event_bus.c) یه جدول ثابت به اندازه `EVENT_COUNT` از اشاره‌گرهای `EventHandler` و `context`ها داریم. موقع دیسپچ، توی زمان `O(1)` اعتبار `type` و غیر `NULL` بودن Handler چک و اجرا میشه:

<div dir="ltr">

```c
bool eventDispatcherDispatch(const EventDispatcher *dispatcher, const SystemEvent *event) {
    if (dispatcher == NULL || event == NULL) {
        return false;
    }
    if ((uint8_t)event->type >= (uint8_t)EVENT_COUNT) {
        return false;
    }
    EventHandler handler = dispatcher->handlers[event->type];
    if (handler == NULL) {
        return false;
    }
    handler(event, dispatcher->contexts[event->type]);
    return true;
}
```

</div>

### مقایسه با الگوی `CallbackUnion`
توی فایل [event_bus.h](./examples/event_bus.h) یه الگوی باحال دیگه هم داریم:

<div dir="ltr">

```c
typedef void (*SimpleCallback)(void);
typedef union {
    struct {
        SimpleCallback onStart;
        SimpleCallback onTick;
        SimpleCallback onStop;
    } named;
    SimpleCallback list[3];
} CallbackUnion;
```

</div>

با این الگو هم می‌تونید خوانا بنویسید `cbGroup.named.onTick = myTick;` و هم توی یه حلقه `for` کل آرایه رو بچرخید (`if (cbGroup.list[i] != NULL) cbGroup.list[i]();`). فقط حواستون به دو تا شرط باشه: همه فیلدهای `named` باید **دقیقاً یه نوع (`SimpleCallback`)** باشن (تا تراز یکی بشه)، و توی حلقه حتماً `!= NULL` رو چک کنید.

---

## ۲. لاگر پورتابل با `<stdarg.h>`، `__FILE__` / `__LINE__` و صفر بایت هزینه در Release

چطور یه تابع مثل `printf` بنویسیم که هر تعداد آرگومان (`...`) بگیره، اسم فایل و شماره خط رو خودکار چاپ کنه، و روی ویندوز بره کنسول و روی AVR/STM32 بره روی UART؟

### جراحی مکانیک `<stdarg.h>` توی [logger.c](./examples/logger.c)
توی توابع با آرگومان متغیر، چهار تا قدم استاندارد داریم:
1. تعریف یه متغیر `va_list args;` برای پیمایش آرگومان‌های ناشناس.
2. صدا زدن `va_start(args, fmt);` که به کامپایلر میگه آرگومان‌های متغیر دقیقاً بعد از `fmt` شروع میشن.
3. فرمت‌کردن امن با **`vsnprintf`** (نسخه‌ای از `snprintf` که `va_list` می‌گیره و جلوی سرریز بافر `messageBuf` رو هم می‌گیره!).
4. بستن پیمایش با **`va_end(args);`** (اگه `va_end` یادتون بره دچار UB میشه).

<div dir="ltr">

```c
void logMessage(LogLevel level, const char *file, uint32_t line, const char *fmt, ...) {
    if (fmt == NULL) {
        return;
    }
    char messageBuf[96];
    char lineBuf[160];

    va_list args;
    va_start(args, fmt);
    vsnprintf(messageBuf, sizeof(messageBuf), fmt, args);
    va_end(args);

    const char *tag = (level == LOG_LEVEL_ERROR) ? "ERR" : "INF";
    snprintf(lineBuf, sizeof(lineBuf), "[%s] %s:%" PRIu32 " | %s",
             tag, extractBaseName(file), line, messageBuf);

    if (activeOutputFn != NULL) {
        activeOutputFn(lineBuf); /* توی AVR/STM32: ارسال روی UART؛ توی تست: بافر حافظه */
    } else {
        printf("%s\n", lineBuf);
    }
}
```

</div>

### قدرت `#if LOG_ENABLED` توی فایل [logger.h](./examples/logger.h)
روی میکروکنترلری با ۳۲ کیلوبایت Flash، وقتی محصول نهایی میشه نمی‌خوایم رشته‌های طولانی دیباگ توی Flash جا بگیرن:

<div dir="ltr">

```c
#if LOG_ENABLED
#define LOG_INFO(...)  logMessage(LOG_LEVEL_INFO, __FILE__, (uint32_t)__LINE__, __VA_ARGS__)
#define LOG_ERROR(...) logMessage(LOG_LEVEL_ERROR, __FILE__, (uint32_t)__LINE__, __VA_ARGS__)
#else
#define LOG_INFO(...)  ((void)0)
#define LOG_ERROR(...) ((void)0)
#endif
```

</div>

به محض اینکه `LOG_ENABLED` رو بذارید `0`:
- همه لاگ‌ها توی Preprocessor میشن `((void)0)` (صفر بایت کد و صفر بایت رشته توی Flash!).
- حتی عبارت‌های دارای عارضه جانبی مثل `LOG_INFO("cnt=%d", ++counter)` اصلاً اجرا نمیشن!
- استفاده از `__VA_ARGS__` (که فرمت و بقیه آرگومان‌ها رو یکجا می‌گیره) ۱۰۰٪ با `-std=c11 -pedantic` سازگاره و نیازی به پسوندهای غیرپورتابل GNU نداره.

---

## ۳. جمع‌بندی معماری Firmware یکپارچه (`Superloop` + `Watchdog` + `EMBEDDED_ASSERT`)

حالا ببینید چطور کل ۱۲ ماژول دوره توی یه **Firmware واقعی بدون سیستم‌عامل (`Bare-Metal Cooperative Superloop`)** کنار هم کار می‌کنن:

<div dir="ltr">

```text
[ Timer0 (AVR) / SysTick (STM32) 1 ms ISR ] ---> sysTickIsrAdvance(1)
[ UART RX ISR ] ------------------------------> spscRingPushFromIsr(rxRing, byte)
                                                       |
   +==================== Cooperative Superloop (while(1)) ====================+
   | 1. nowMs = sysTickGetMs() (Atomic via SREG / PRIMASK)                    |
   | 2. Drivers & Callbacks: keyProcess(&btn, elapsed) / ByteStream (DriverOps)|
   | 3. Drain SPSC queue -> push SystemEvent -> eventDispatcherDispatch()     |
   | 4. Log & Telemetry: LOG_INFO(...) / serializeTelemetryBe()               |
   | 5. Kick Watchdog: wdt_reset() (AVR) / HAL_IWDG_Refresh() (STM32)         |
   +==========================================================================+
          | (On invariant violation: EMBEDDED_ASSERT fails)
          v
   [ Fault Hook -> Safe State (Outputs OFF) -> Controlled WDT/IWDG Reset ]
```

</div>

### چرا توی میکروکنترلر `assert()` استاندارد و `exit()` نداریم؟
توی کامپیوتر وقتی `exit(EXIT_FAILURE)` می‌زنید، سیستم‌عامل برنامه رو می‌بنده. توی میکروکنترلر هیچ سیستم‌عاملی پشت `main()` نیست! اگه یه باگ مرگبار پیش بیاد و موتور یا هیتر روشن مونده باشه، توقف بی‌صدا یعنی فاجعه سخت‌افزاری!

برای همین توی [embedded_assert.h](./examples/embedded_assert.h) و [embedded_assert.c](./examples/embedded_assert.c) ماکروی `EMBEDDED_ASSERT(expr)` رو ساختیم که با عملگر رشته‌ساز **`#expr`** متن شرط خطادار، فایل و خط رو برمی‌داره و یه **`FaultHookFn`** رو صدا می‌زنه:

<div dir="ltr">

```c
#define EMBEDDED_ASSERT(expr)                                        \
    do {                                                             \
        if (!(expr)) {                                               \
            embeddedAssertFail(__FILE__, (uint32_t)__LINE__, #expr); \
        }                                                            \
    } while (0)
```

</div>

1. توی `enterSafeStateHook` اول تمام خروجی‌های حساس خاموش میشن (**Safe State**؛ مثلاً خاموش‌کردن LED/رله/موتور).
2. روی Host بدون بسته‌شدن فرایند تست (`exit()`) می‌تونیم توی `CTest` با `embeddedAssertSetHook` شکست شرط رو آزمایش کنیم!
3. روی برد واقعی، بعد از ثبت خطا و رفتن به وضعیت ایمن، منتظر تایمر نگهبان (**Watchdog Timer**) می‌مونیم تا دستگاه خیلی تمیز ریست بشه.

> [!NOTE]
> **نکته معماری AVR در برابر ARM Cortex-M / STM32 (`Watchdog` و `Fault Handler`):**
> - **توی AVR:** تایمر نگهبان از `<avr/wdt.h>` (`wdt_enable(WDTO_1S)` و `wdt_reset()` تهِ هر دور سالم Superloop) فعال میشه.
> - **توی STM32 (ARM Cortex-M):** از **IWDG** (`HAL_IWDG_Refresh()`) یا **WWDG** و همچنین **`HardFault_Handler()`** استفاده میشه تا لحظه بروز خطای سخت‌افزاری یا نرم‌افزاری، اول عملگرها برن توی Safe State و بعد MCU ریست بشه!

خروجی کامل دمو روی Host ([m12_events_and_architecture_demo.c](./examples/m12_events_and_architecture_demo.c)):

<!-- OUTPUT_START:m12_events_and_architecture_demo -->
<div dir="ltr">

```text
[INF] m12_events_and_architecture_demo.c:20 | Dispatcher: keyId=1 pressed=YES -> LED=ON
[ERR] m12_events_and_architecture_demo.c:26 | Dispatcher: sensor=2 over-temp=85 C
CallbackUnion slot 0 executed
CallbackUnion slot 1 executed
[ERR] embedded_assert.c:17 | ASSERT FAILED at D:/Hamsa/Projects/EmbeddedC-Tutorials-and-Challenges/modules/12-events-logger-
SafeState active: LED forced OFF (ready for WDT/IWDG reset)
```

</div>
<!-- OUTPUT_END:m12_events_and_architecture_demo -->

### شبیه‌سازی زنده لاگر UART روی AVR در Wokwi
نسخه AVR همین لاگر و جدول رویدادها توی [avr_logger_main.c](./avr/avr_logger_main.c) با تنظیمات [wokwi.toml](./avr/wokwi_logger/wokwi.toml) و [diagram.json](./avr/wokwi_logger/diagram.json) آماده اجرا است.

خروجی شبیه‌سازی‌شده روی UART میکروکنترلر `ATmega328P` (`simavr`):

<!-- OUTPUT_START:avr_m12_logger -->
<div dir="ltr">

```text
[INF] avr_logger_main.c:48 | AVR UART Logger ready
[ERR] avr_logger_main.c:41 | AVR Alert: sensor=1 temp=82 C
```

</div>
<!-- OUTPUT_END:avr_m12_logger -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **خواندن هم‌زمان چند عضو از یک `union`:** در `SystemEvent` یا `DeviceCommand` فقط عضوی معتبر است که مطابق `type` آخرین بار نوشته شده باشد.
> 2. **استفاده از `malloc` در الگوهای Factory یا Event Queue:** در میکروکنترلرها از آرایه ثابت (`Static Pool`) استفاده کنید تا حافظه تمام یا تکه‌تکه نشود.
> 3. **قرار دادن `delay` در Superloop:** توقف در حلقه اصلی باعث می‌شود تغذیه Watchdog عقب بیفتد و دستگاه بی‌دلیل ریست شود.
> 4. **فراموش‌کردن `va_end(args)` در توابع `<stdarg.h>`:** همیشه بلافاصله پس از `vsnprintf` دستور `va_end` را صدا بزنید.

---

## تمرین‌ها

### تمرین ۱ (متوسط - بارم ۶): سطوح هشدار ماشین صنعتی (`dispatchMachineAlert`)
با تعریف سه سطح هشدار و جدول توابع زیر، تابع توزیع هشدار را طوری بنویسید که با کنترل محدوده `level` و `NULL` بودن جدول یا خانه جدول، Handler متناظر را فراخوانی کند:
<div dir="ltr">

```c
typedef enum {
    ALERT_NORMAL = 0,
    ALERT_WARNING,
    ALERT_CRITICAL,
    ALERT_LEVEL_COUNT
} AlertLevel;

typedef void (*AlertHandlerFn)(uint8_t machineId, void *ctx);
bool dispatchMachineAlert(const AlertHandlerFn *handlers, AlertLevel level, uint8_t machineId, void *ctx);
```

</div>
- **شرایط مرزی:** اگر `handlers == NULL || (uint8_t)level >= (uint8_t)ALERT_LEVEL_COUNT || handlers[level] == NULL` بود `false` برگرداند.

### تمرین ۲ (متوسط - بارم ۵): واحد کنترل دستگاه‌ها با Tagged `union` (`DeviceCommand`)
ساختارهای فرمان فن و پمپ را با برچسب `DeviceCommandType` بسازید و تابع `executeDeviceCommand` را طوری بنویسید که **فقط** عضو فعال `union` را بخواند و یک معیار عددی خروجی (`speedPercent` برای فن و `flowRateMlPerSec + targetPressureKpa` یا معادل مشخص در `*outMetric`) تولید کند:
<div dir="ltr">

```c
typedef enum {
    CMD_FAN = 0,
    CMD_PUMP
} DeviceCommandType;

typedef struct { uint8_t speedPercent; } FanCommand;
typedef struct { uint16_t flowRateMlPerSec; uint16_t targetPressureKpa; } PumpCommand;

typedef union {
    FanCommand fan;
    PumpCommand pump;
} DeviceCommandData;

typedef struct {
    DeviceCommandType type;
    DeviceCommandData data;
} DeviceCommand;

bool executeDeviceCommand(const DeviceCommand *cmd, uint32_t *outMetric);
```

</div>
- **شرایط مرزی:** چک `cmd == NULL || outMetric == NULL`، رد `speedPercent > 100U` برای فن و رد `cmd->type` نامعتبر (`false`).

### تمرین ۳ (متوسط - بارم ۵): کارخانه درایور سنسور بدون `malloc` (`createStaticSensor`)
با الگوی `Static Pool` (چهار درایور ثابت از پیش تعریف‌شده برای ۴ گذرگاه، بدون حتی یک `malloc`)، تابع کارخانه زیر را پیاده‌سازی کنید تا آدرس `const SensorDriver *` متناظر با `bus` را برگرداند:
<div dir="ltr">

```c
typedef enum {
    BUS_I2C = 0,
    BUS_SPI,
    BUS_UART,
    BUS_ANALOG,
    BUS_COUNT
} SensorBusType;

typedef struct {
    SensorBusType bus;
    bool (*init)(void);
    int32_t (*readSample)(void);
} SensorDriver;

const SensorDriver *createStaticSensor(SensorBusType bus);
```

</div>
- **شرایط مرزی:** اگر `(uint8_t)bus >= (uint8_t)BUS_COUNT` بود `NULL` برگرداند؛ در غیر این صورت اشاره‌گر به درایور ایستا با `init != NULL` و `readSample != NULL` برگرداند.

### تمرین ۴ (مقدماتی - بارم ۴): توسعه لاگر با سطح `LOG_WARN` و تست `LOG_ENABLED == 0`
در ماژول لاگر (`logger_sol.h` / `.c`) علاوه بر `LOG_INFO` و `LOG_ERROR`، سطح `LOG_LEVEL_WARN` (`LOG_WARN(...)`) را با توابع `loggerSetSink(LogSinkFn)` و `logWrite(...)` اضافه کنید:
<div dir="ltr">

```c
typedef enum {
    LOG_LEVEL_INFO = 0,
    LOG_LEVEL_WARN,
    LOG_LEVEL_ERROR
} LogLevel;

typedef void (*LogSinkFn)(const char *line);

void loggerSetSink(LogSinkFn sink);
void logWrite(LogLevel level, const char *file, uint32_t line, const char *fmt, ...);
```

</div>
- **شرایط مرزی:** هر سه ماکرو در حالت `LOG_ENABLED == 0` باید دقیقاً به `((void)0)` بسط پیدا کنند تا حتی عبارتی مثل `LOG_WARN("x=%d", ++counter)` هیچ تغییری در `counter` ندهد و بدون هشدار کامپایل شود.

### تمرین ۵ (متوسط - بارم ۴): ماکروی `SOL_EMBEDDED_ASSERT` و انتقال به وضعیت ایمن
سیستم Assert غیرکشنده با قابلیت تزریق Hook برای تست روی Host و رفتن به وضعیت ایمن روی سخت‌افزار را پیاده‌سازی کنید:
<div dir="ltr">

```c
typedef void (*SolFaultHookFn)(const char *file, uint32_t line, const char *expr);
void solAssertSetHook(SolFaultHookFn hook);
void solAssertFail(const char *file, uint32_t line, const char *expr);

#define SOL_EMBEDDED_ASSERT(expr)                               \
    do {                                                        \
        if (!(expr)) {                                          \
            solAssertFail(__FILE__, (uint32_t)__LINE__, #expr); \
        }                                                       \
    } while (0)
```

</div>
- **شرایط مرزی:** بسته‌بودن کامل در `do { ... } while (0)` (سازگار با `if/else` بدون آکولاد)، ارسال نام فایل و خط و متن شرط (`#expr`) به Hook ثبت‌شده، و ایمن در برابر `hook == NULL` بدون صدا زدن `exit()`.

---

## چک‌لیست مرور نهایی دوره

- [ ] هیچ `union` بدون برچسب `enum` یا روی عضو غیرفعال خوانده نمی‌شود.
- [ ] ماکروهای لاگر با `-std=c11 -pedantic` کامپایل می‌شوند، از `va_end` استفاده می‌کنند و در `LOG_ENABLED == 0` هیچ کدی تولید نمی‌کنند.
- [ ] در هیچ درایور یا سوپرلوپی از `malloc` یا `delay` مسدودکننده استفاده نشده است و خطاهای بحرانی به جای `exit()` به `Safe State` + `Watchdog` (`wdt_reset` / `IWDG`) هدایت می‌شوند.
- [ ] اکنون تمام مسیر از `<stdint.h>` و نقشه حافظه تا درایورهای چندریختی و معماری کامل Firmware قابل حمل را روی PC، AVR و STM32 در اختیار دارم.

</div>
