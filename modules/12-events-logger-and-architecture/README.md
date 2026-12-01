<div dir="rtl">

# ماژول ۱۲: معماری رویدادمحور (`Tagged union`)، لاگر `<stdarg.h>` و پروژه نهایی Firmware (`Superloop + Watchdog`)

## خب دوستان، وقتشه همه قطعات پازل رو توی یک Firmware کامل کنار هم بچینیم!

توی ماژول‌های `01` تا `11` تک‌تک ابزارهای مهندسی رو ساختیم: از `<stdint.h>`، پوینتر، بیت‌ماسک، سریالسازی، اتمیسیتی و تایمر `1 ms` گرفته تا `HAL`، کتابخانه‌سازی `Semi-OOP`، `Callback` و درایورهای چندریختی. حالا برای بستن یک سیستم نهفته واقعی سه تا قطعه نهایی لازم داریم:

1. **یک گذرگاه رویداد سبک بدون انفجار `switch-case`:** رویدادهای مختلف (کلید، تایمر، هشدار سنسور) هر کدوم داده خاص خودشان رو دارن و باید توی کمترین RAM و بدون زنجیره‌های طولانی شرطی، مستقیم به Handler خودشون برسن.
2. **یک لاگر پورتابل واقعی (`<stdarg.h>` + `__FILE__`/`__LINE__`):** که توی دیباگ روی ویندوز بره به کنسول و روی AVR/STM32 بره روی UART، و توی نسخه نهایی با یک ماکرو صفر بایت فضا بگیره.
3. **چیدمان کل سیستم توی `main()` (`Superloop` + `Watchdog` + `EMBEDDED_ASSERT`):** که اگه خطای مرگباری رخ داد مثل کامپیوتر به `exit()` تکیه نکنه و سخت‌افزار رو ببره توی وضعیت ایمن (`Safe State`).

---

## ۱. مدیریت رویداد با Tagged `union` + جدول `Function Pointer`ها

برای اینکه رویدادهای مختلف الکی RAM مصرف نکنن، داده‌هاشون رو می‌ریزیم توی یک `union` و با یه `enum EventType` مشخص می‌کنیم دقیقاً کدوم عضو الان معتبره:

<div dir="ltr">

```c
typedef struct {
    EventType type;   /* مشخص می‌کند کدام عضو union معتبر است */
    EventData data;   /* حافظه مشترک بین رویداد کلید، تایمر و سنسور */
} SystemEvent;

typedef void (*EventHandler)(const SystemEvent *event, void *context);
```

</div>

حالا به‌جای یه `switch-case` طولانی، یه آرایه از اشاره‌گر به توابع (`EventHandler handlers[EVENT_COUNT]`) می‌سازیم؛ هر بار رویدادی میاد، بازه `type` و `!= NULL` بودن خانه جدول رو چک می‌کنیم و مستقیم تابع مربوطه رو اجرا می‌کنیم ([event_bus.h](./examples/event_bus.h) / [event_bus.c](./examples/event_bus.c)).

### مقایسه با الگوی `CallbackUnion`
توی فایل [event_bus.h](./examples/event_bus.h) الگوی `CallbackUnion` رو هم می‌بینید که یه `struct` از Callbackهای اسم‌دار (`onStart`, `onTick`, `onStop`) رو کنار آرایه `list[3]` توی یک `union` می‌ذاره. اینطوری هم می‌تونید با اسم خاص صداش بزنید و هم با حلقه `for` کل آرایه رو بگردید؛ فقط یادتون باشه همه اعضا باید دقیقاً از **یک نوع Function Pointer** باشن و توی حلقه حتماً `!= NULL` چک بشه.

---

## ۲. لاگر پورتابل با `<stdarg.h>` و `__FILE__` / `__LINE__`

برای ساخت تابع لاگ با تعداد آرگومان نامحدود، میایم سراغ `<stdarg.h>` (`va_list`, `va_start`, `vsnprintf`, `va_end`) و خروجی رو از طریق یه Function Pointer (`LogOutputFn`) روی ویندوز می‌فرستیم به `stdout` و روی AVR/STM32 می‌فرستیم روی **UART** ([logger.h](./examples/logger.h) / [logger.c](./examples/logger.c)):

- وقتی `LOG_ENABLED == 1` باشه: ماکروهای `LOG_INFO(...)` و `LOG_ERROR(...)` خودکار اسم فایل (`__FILE__`) و شماره خط (`__LINE__`) رو می‌چسبونن به پیام.
- وقتی `LOG_ENABLED == 0` باشه: هر دو ماکرو تبدیل میشن به `((void)0)` تا توی نسخه نهایی Flash و RAM مصرف نکنن و حتی عبارت‌های داخلشون هم اجرا نشن!

---

## ۳. جمع‌بندی معماری Firmware یکپارچه (`Superloop` + `Watchdog` + `EMBEDDED_ASSERT`)

حالا ببینید چطور **تمام ۱۲ ماژول دوره** کنار هم توی یک Firmware بدون سیستم‌عامل (`Bare-Metal Cooperative Superloop`) کار می‌کنن:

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

- **چرا توی میکروکنترلر `exit()` نداریم؟** توی فایل‌های [embedded_assert.h](./examples/embedded_assert.h) و [embedded_assert.c](./examples/embedded_assert.c) به‌جای بستن برنامه، از `EMBEDDED_ASSERT(expr)` استفاده می‌کنیم که خطا رو لاگ می‌کنه، سخت‌افزار رو می‌بره توی **وضعیت ایمن (`Safe State`)** و کنترل رو می‌ده دست **Watchdog Timer** تا دستگاه تمیز ریست بشه.

> [!NOTE]
> **نکته معماری AVR در برابر ARM Cortex-M / STM32 (`Watchdog` و `Fault Handler`):**
> - **در AVR:** تایمر نگهبان از `<avr/wdt.h>` (`wdt_enable(WDTO_1S)` و `wdt_reset()`) فعال میشه.
> - **در STM32 (ARM Cortex-M):** از واحد **IWDG** (`HAL_IWDG_Refresh`) و همچنین **`HardFault_Handler()`** استفاده میشه تا پیش از ریست شدن MCU، پورت‌های حساس و عملگرها در وضعیت ایمن قرار بگیرن!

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
نسخه AVR همین لاگر و جدول رویدادها توی [avr_logger_main.c](./avr/avr_logger_main.c) با تنظیمات [wokwi.toml](./avr/wokwi_logger/wokwi.toml) و [diagram.json](./avr/wokwi_logger/diagram.json) آماده‌ست.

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

## اشتباهات رایج

> [!CAUTION]
> 1. **خواندن هم‌زمان چند عضو از یک `union`:** در `SystemEvent` یا `DeviceCommand` فقط عضوی معتبر است که مطابق فیلد `type` آخرین بار نوشته شده است.
> 2. **استفاده از `malloc` در الگوهای Factory یا Event Queue:** در میکروکنترلرها به‌جای `malloc` از استخر ایستا (`static`) و ساختارهای ثابت استفاده کنید.
> 3. **قرار دادن `delay` در Superloop:** توقف در حلقه اصلی باعث ریست ناخواسته Watchdog می‌شود.
> 4. **جا انداختن `va_end(args)` در توابع `<stdarg.h>`:** همیشه پس از `va_start`، کار را با `va_end` ببندید.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **سطوح هشدار ماشین صنعتی (`dispatchMachineAlert`):** جدول Handler برای سه سطح عادی، هشدار و خطرناک (`AlertLevel`) جهت واکنش فوری در وضعیت خطر. | اعتبارسنجی محدوده `enum AlertLevel` و `NULL` بودن Handler. | ۶ |
| **۲** | **واحد کنترل دستگاه‌ها (`DeviceCommand`):** مدیریت دستورات فن (سرعت) و پمپ (دبی و فشار) با `enum` + `union`. | خواندن **فقط** عضو مطابق با `cmd->type`. | ۵ |
| **۳** | **کارخانه درایور سنسور بدون `malloc` (`createStaticSensor`):** بازگرداندن اشاره‌گر به درایورهای ایستا (الگوی `Static Pool`) برای گذرگاه‌های I2C، SPI، UART و Analog. | بدون `malloc`؛ کنترل `bus >= BUS_COUNT`. | ۵ |
| **۴** | **توسعه لاگر با سطح `LOG_WARN` و تست `LOG_ENABLED == 0`:** اطمینان از اینکه در حالت `LOG_ENABLED == 0` حتی عبارت `++counter` داخل `LOG_INFO` اجرا نمی‌شود. | بدون هشدار کامپایلر در هر دو حالت `0` و `1`. | ۴ |
| **۵** | **`EMBEDDED_ASSERT` و انتقال به وضعیت ایمن (`solAssertSetHook`):** ماکرویی که بدون `exit()` هنگام شکست شرط، Hook وضعیت ایمن (`file`, `line`, `expr`) را صدا بزند. | بسته در `do { ... } while (0)` و قابل تست روی Host بدون بسته‌شدن فرایند تست. | ۴ |

---

## چک‌لیست مرور نهایی دوره

- [ ] هیچ `union` بدون Tag یا روی عضو غیرفعال خوانده نمی‌شود.
- [ ] ماکروهای لاگر با `-std=c11 -pedantic` بدون پسوند GNU کامپایل می‌شوند و در `LOG_ENABLED == 0` هیچ کدی تولید نمی‌کنند.
- [ ] در هیچ درایور یا سوپرلوپی از `malloc` یا `delay` مسدودکننده استفاده نشده است و خطاهای بحرانی به Safe State + Watchdog (`wdt_reset` / `IWDG`) هدایت می‌شوند.

</div>
