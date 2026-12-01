<div dir="rtl">

# ماژول ۱۱: اشاره‌گر به تابع، الگوی `Callback` و `Polymorphism` در درایورنویسی (`DriverOps`)

## بحران وابستگی توی کد: وقتی دکمه به LED قفل میشه و درایورها تکرار میشن!

توی ماژول ۱۰ یاد گرفتیم چطور یه کتابخانه `Semi-OOP` با **ویژگی‌ها (`Properties`)** و **متدها (`Methods`)** بسازیم. اما به محض اینکه بخواید پروژه رو بزرگ‌تر کنید، دو تا مشکل معماری حسابی جلوی پاتون رو می‌گیرن:

1. **گره خوردن درایورها به هم (`Tight Coupling`):**
   توی `main` ماژول ۱۰ مجبور بودید هی بپرسید `if (keyProcess(...) == KEY_EVENT_PRESS) ledToggle(&led);`. اگه هم این خط رو ببرید توی `key.c`، درایور کلید مجبور میشه `#include "led.h"` کنه! فردا که روی برد جدید می‌خواید با همین دکمه یه **Buzzer** یا **Relay** یا **منوی LCD** رو کنترل کنید، مجبورید کد کتابخانه عمومی `key.c` رو دستکاری کنید!
2. **تکرار درایورهای هم‌کار:**
   فرض کنید یه تابع `sendBanner()` برای فرستادن پیام تشخیصی می‌نویسید. روی میز کار باید خروجی بره توی **بافر RAM** (برای تست واحد)، روی برد آزمایشی بره روی **UART**، و روی نمایشگر بره روی **SPI**. بدون یه رابط مشترک، مجبورید سه تا تابع تکراری `sendBannerToMem`، `sendBannerToUart` و `sendBannerToSpi` بنویسید!

کلید طلایی حل هر دو مشکل توی زبان C یه مفهوم واحد هست: **اشاره‌گر به تابع (`Function Pointer`)** که بهمون اجازه میده به کتابخونه‌ها **رفتار (`Behavior`)** بدیم و درایورهای **چندریختی (`Polymorphic`)** بسازیم.

---

## ۱. آموزش پایه اشاره‌گر به تابع (`Function Pointer`) و جدول توابع (`Jump Table`)

تا اینجای دوره با اشاره‌گرهایی مثل `int32_t *` کار کردیم که **آدرس یه داده** توی RAM رو نگه می‌دارن. اما توی حافظه برنامه (`.text` داخل Flash)، هر تابعی هم یه آدرس شروع داره! **اشاره‌گر به تابع** متغیریه که آدرس یه تابع رو توی خودش نگه می‌داره تا بتونیم تابع رو **غیرمستقیم** و توی زمان اجرا (`Run-Time`) صدا بزنیم.

### آناتومی سینتکس (چرا پرانتز حیاتیه؟)
فرض کنید یه تابع داریم که یه `int32_t` می‌گیره و `void` برمی‌گردونه: `void logTick(int32_t ms);`.
اشاره‌گر به این تابع دقیقاً هم‌شکل خودِ امضای تابع نوشته میشه، فقط جای اسم تابع می‌ذاریم `(*ptrName)`:

<div dir="ltr">

```c
void (*tickHandler)(int32_t);
/* ^        ^           ^
   |        |           +-- لیست نوع ورودی‌های تابع
   |        +-- پرانتز دور * الزامیه: یعنی یه اشاره‌گر به تابع!
   +-- نوع خروجی تابع
*/
```

</div>

> **فرق سرنوشت‌ساز یه جفت پرانتز:**
> - `int *func(int a);` ← تابعی هست که `int` می‌گیره و **اشاره‌گر به `int`** برمی‌گردونه!
> - `int (*func)(int a);` ← **اشاره‌گر به تابعی** هست که `int` می‌گیره و `int` برمی‌گردونه!

### چهار حالت پرکاربرد ورودی و خروجی + ساده‌سازی با `typedef`
| حالت ورودی/خروجی | تعریف مستقیم | تعریف تمیز با `typedef` (`PascalCase` بدون `_t`) |
|---|---|---|
| بدون ورودی، بدون خروجی | `void (*fn)(void);` | `typedef void (*SimpleCallback)(void);` |
| با ورودی، بدون خروجی | `void (*fn)(KeyEvent, void *);` | `typedef void (*KeyCallback)(KeyEvent ev, void *ctx);` |
| بدون ورودی، با خروجی | `int32_t (*fn)(void);` | `typedef int32_t (*SensorReadFn)(void);` |
| با ورودی و خروجی | `bool (*fn)(int32_t, int32_t, int32_t *);` | `typedef bool (*MathOpFn)(int32_t a, int32_t b, int32_t *out);` |

### آرایه اشاره‌گر به توابع (`Function Pointer Array` / Jump Table)
وقتی با `typedef` یه اسم خوش‌دست مثل `MathOpFn` ساختید، می‌تونید مثل هر متغیر دیگه‌ای بذاریدش توی آرایه و زنجیره‌های طولانی `switch-case` رو تبدیل کنید به یه جستجوی سریع `O(1)`:

<div dir="ltr">

```c
static bool opAdd(int32_t a, int32_t b, int32_t *out) { *out = a + b; return true; }
static bool opSub(int32_t a, int32_t b, int32_t *out) { *out = a - b; return true; }

static const MathOpFn mathTable[2] = { opAdd, opSub };

bool runMath(size_t opIdx, int32_t a, int32_t b, int32_t *out) {
    if (out == NULL || opIdx >= 2U || mathTable[opIdx] == NULL) {
        return false; /* چک هم‌زمان مرز آرایه و NULL بودن تابع! */
    }
    return mathTable[opIdx](a, b, out);
}
```

</div>

---

## ۲. گذار از وابستگی سفت به الگوی `Callback` (`Property-Only` ← `Behavior`)

### الف) طراحی شکننده (بدون Callback)
فرض کنید می‌خوایم دکمه‌مون موقع فشرده‌شدن یه LED رو روشن و خاموش کنه؛ بدون Callback مجبوریم توی `keyProcess` مستقیم اسم `ledToggle` رو بنویسیم:
- `key.c` برای همیشه می‌چسبه به `led.h`.
- اگه توی دو جای برنامه بخواید دکمه ۱ چراغ رو بزنه و دکمه ۲ رله رو، یا باید پر از `if/else` کنید یا دو تا کتابخانه جدا بنویسید!

### ب) راه‌حل حرفه‌ای با `Callback` + `void *context`
به‌جای اینکه `Key` بدونه چه کاری باید بکنه، فقط از بیرون یه **شماره تماس (Function Pointer)** و یه **بسته داده همراه (`void *context`)** تحویل می‌گیره ([key_callback.h](./examples/key_callback.h) و [key_callback.c](./examples/key_callback.c)):

<div dir="ltr">

```c
/* key_callback.h */
typedef void (*KeyCallback)(KeyEvent event, void *context);

typedef struct {
    Key baseKey;             /* ترکیب (Composition): ویژگی‌های قبلی Key سر جاشون هستن */
    KeyCallback callback;    /* تابعی که موقع وقوع رویداد صدا زده میشه */
    void *context;           /* آدرس شیء مقصد (مثلاً &statusLed) بدون نیاز به گلوبال! */
    bool callbackEnabled;    /* امکان قطع موقت واکنش (مثلاً توی حالت شب) */
} CallbackKey;
```

</div>

حالا ببینید توی `callbackKeyProcess` در [key_callback.c](./examples/key_callback.c) چه اتفاقی می‌افته:

<div dir="ltr">

```c
void callbackKeyProcess(CallbackKey *cbKey, uint16_t elapsedMs) {
    if (cbKey == NULL) {
        return;
    }
    KeyEvent ev = keyProcess(&cbKey->baseKey, elapsedMs);
    if (ev != KEY_EVENT_NONE && cbKey->callbackEnabled && cbKey->callback != NULL) {
        cbKey->callback(ev, cbKey->context);
    }
}
```

</div>

<div dir="ltr">

```text
[ key_callback.c ] ---> if (enabled && cb != NULL) cb(ev, ctx) ---> [ onKeyAction() ] ---> ledToggle(led)
  (بی‌خبر از LED!)                                                    (توی لایه app)
```

</div>

### چرا فرستادن `void *context` انقدر حیاتیه؟
فکر کنید دو تا دکمه مستقل (`btnRoom1` و `btnRoom2`) دارید که هر کدوم باید چراغ اتاق خودش رو بزنه. اگه Callback فقط `(KeyEvent event)` می‌گرفت، تابع واکنش از کجا می‌فهمید کدوم LED رو روشن کنه مگر اینکه متغیر گلوبال بذارید؟ با `void *context` موقع ثبت Callback، آدرس `&led1` رو میدیم به دکمه ۱ و `&led2` رو میدیم به دکمه ۲ — **یه تابع واکنش واحد، صفر متغیر گلوبال!**

و این سه تا قانون طلایی Callbackها رو همیشه یادتون باشه:
1. **چک قطعی `cb != NULL` قبل از صدا زدن:** اگه یادتون بره و `callback == NULL` صدا زده بشه، روی AVR پردازنده می‌پره آدرس `0x0000` (ریست پنهان!) و روی ARM Cortex-M می‌ره توی `HardFault`.
2. **امکان Enable/Disable (`callbackKeySetEnabled`):** برای سناریوهایی مثل حالت شب که سنسور هنوز داره کار می‌کنه اما آژیر یا اعلان باید موقتاً ساکت بشه.
3. **سرعت بالا و صفر `delay`:** Callback مستقیم وسط مسیر حلقه اصلی اجرا میشه و نباید سیستم رو معطل کنه.

---

## ۳. چندریختی (`Polymorphism`) توی C خالص با `DriverOps / VTable`

حالا بریم پله آخر این فصل: چطور یه تابع سطح بالا (`streamSendString` یا `sendBanner`) بنویسیم که هم بتونه با **بافر RAM** کار کنه، هم **پورت UART**، هم **SPI** و هم هر درایور آینده، بدون اینکه اصلاً اسم هیچ‌کدومشون رو بدونه؟

توی زبان‌هایی مثل C++ این کار رو با `virtual` و `Interface` انجام میدن؛ توی C خالص هم دقیقاً همون الگو رو خودمون با دو تا `struct` می‌سازیم ([byte_stream.h](./examples/byte_stream.h) و [byte_stream.c](./examples/byte_stream.c)):

1. **جدول عملیات (`StreamOps` / `VTable`):** ساختاری که فقط اشاره‌گر به توابع قرارداد رو نگه می‌داره:
<div dir="ltr">

```c
typedef struct {
    bool (*init)(void *ctx);
    bool (*writeByte)(void *ctx, uint8_t byteVal);
    bool (*readByte)(void *ctx, uint8_t *outByte);
} StreamOps;
```

</div>

2. **دسته رابط (`ByteStream`):** پیوند بین «رفتار مشترک (`ops`)» و «داده‌های اختصاصی اون درایور (`ctx`)»:
<div dir="ltr">

```c
typedef struct {
    const StreamOps *ops;
    void *ctx;
} ByteStream;
```

</div>

<div dir="ltr">

```text
  streamSendString(ByteStream *target, "hal-ok")  <-- یه تابع مشترک، کاملاً مستقل از سخت‌افزار!
                   |
          target->ops->writeByte(target->ctx, b)
             /                       \
            v                         v
  [ memStreamOps ]              [ upperStreamOps ]
  (MemStreamCtx in RAM)         (UpperStreamCtx: uppercase, readByte = NULL)
```

</div>

3. **توابع محافظت‌شده توی لایه رابط (`byte_stream.c`):**
   به چک‌های زنجیره‌ای `NULL` دقت کنید — مخصوصاً وقتی یه درایور فقط-نوشتنیه و متد `readByte`ش رو `NULL` گذاشتن:
<div dir="ltr">

```c
bool streamReadByte(ByteStream *stream, uint8_t *outByte) {
    if (stream == NULL || stream->ops == NULL || stream->ops->readByte == NULL || outByte == NULL) {
        return false;
    }
    return stream->ops->readByte(stream->ctx, outByte);
}
```

</div>

4. **وصل‌کردن درایور واقعی با تابع `Bind`:**
<div dir="ltr">

```c
static const StreamOps memStreamOps = {
    .init = memInit,
    .writeByte = memWrite,
    .readByte = memRead
};

bool memStreamBind(ByteStream *stream, MemStreamCtx *ctx) {
    if (stream == NULL || ctx == NULL) {
        return false;
    }
    stream->ops = &memStreamOps;
    stream->ctx = ctx;
    return true;
}
```

</div>

> [!NOTE]
> **الگوی صنعتی توی هسته لینوکس (`struct file_operations`)، Zephyr و STM32:**
> این دقیقاً همون معماری **VTable در C** هست که توی هسته لینوکس (`struct file_operations` با فیلدهای `.open`، `.read`، `.write`، `.ioctl`)، سیستم‌عامل **Zephyr RTOS** (`const struct device *dev` + `dev->api`) و درایورهای لایه‌بندی‌شده **STM32** استفاده میشه! یعنی الان دیگه دارید دقیقاً مثل طراح‌های هسته سیستم‌عامل کد می‌زنید.

خروجی واقعی دمو روی Host ([m11_callbacks_and_polymorphism_demo.c](./examples/m11_callbacks_and_polymorphism_demo.c)):

<!-- OUTPUT_START:m11_callbacks_and_polymorphism_demo -->
<div dir="ltr">

```text
Callback toggled LED -> ON
MemStream received 6 bytes: hal-ok
UpperStream output: HAL-OK
```

</div>
<!-- OUTPUT_END:m11_callbacks_and_polymorphism_demo -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **فراخوانی Function Pointer یا متد داخل `Ops` پیش از چک `!= NULL`:** هم در Callback و هم در VTable (`stream->ops->readByte`) همیشه پیش از صدا زدن، غیر `NULL` بودن را بررسی کنید.
> 2. **کست اشتباه `void *ctx`:** نوع ساختار داخل پیاده‌سازی درایور (`MemStreamCtx *`) باید دقیقاً همان نوعی باشد که هنگام `Bind()` تحویل داده شده است؛ و `ctx == NULL` داخل هر متد درایور باید چک شود.
> 3. **آرایه `StreamOps` غیر-`const` روی میکروکنترلر:** جدول توابع `memStreamOps` را حتماً **`static const`** تعریف کنید تا در Flash بماند و SRAM مصرف نکند!
> 4. **گذاشتن `delay` inside Callback یا متدهای `DriverOps`:** رفتارهای ثبت‌شده باید غیرمسدودکننده و سریع باشند.

---

## تمرین‌ها

### الف) تمرین‌های جدول توابع و Function Pointer Array (۱ تا ۴)

#### تمرین ۱ (مقدماتی - بارم ۳): ماشین‌حساب با جدول توابع
با تعریف نوع‌های زیر، چهار عمل اصلی (`ADD`, `SUB`, `MUL`, `DIV`) را با آرایه Function Pointer پیاده‌سازی کنید:
<div dir="ltr">

```c
typedef enum {
    MATH_OP_ADD = 0,
    MATH_OP_SUB,
    MATH_OP_MUL,
    MATH_OP_DIV,
    MATH_OP_COUNT
} MathOpType;

typedef bool (*MathOpFn)(int32_t a, int32_t b, int32_t *outResult);
bool calcExecute(MathOpType op, int32_t a, int32_t b, int32_t *outResult);
```

</div>
- **شرایط مرزی:** کنترل `outResult == NULL`، `op >= MATH_OP_COUNT` و تقسیم بر صفر (`b == 0` → `false`).

#### تمرین ۲ (متوسط - بارم ۴): جدول دستورات سیستم (`runSystemCommand`)
تابعی بنویسید که بر اساس اندیس دستور (`cmdIdx`)، تابع متناظر از جدول دستورات را با آرگومان `ctx` اجرا کند:
<div dir="ltr">

```c
typedef bool (*SystemCmdFn)(void *ctx);
bool runSystemCommand(const SystemCmdFn *table, size_t tableLen, size_t cmdIdx, void *ctx);
```

</div>
- **شرایط مرزی:** اگر `table == NULL || cmdIdx >= tableLen || table[cmdIdx] == NULL` بود `false` برگرداند.

#### تمرین ۳ (متوسط - بارم ۴): خط لوله پردازش مرحله‌ای (`runPipeline`)
تابعی بنویسید که آرایه‌ای از توابع پردازشی (`steps`) را به ترتیب روی `*value` اعمال کند و به محض شکست هر مرحله (`false`) متوقف شود:
<div dir="ltr">

```c
typedef bool (*PipelineStepFn)(int32_t *value);
bool runPipeline(const PipelineStepFn *steps, size_t stepCount, int32_t *value);
```

</div>
- **شرایط مرزی:** چک `steps == NULL || value == NULL` و `steps[i] == NULL`؛ اگر `stepCount == 0U` (با `steps != NULL && value != NULL`) مقدار `true`.

#### تمرین ۴ (متوسط - بارم ۵): سیاست افزایش حقوق کارمند (`Employee`)
ساختار `Employee` را با یک اشاره‌گر به تابعِ سیاست افزایش حقوق تعریف کنید و تابعی بنویسید که باسابقه‌ترین کارمند را پیدا کرده و سیاست خودش (`raisePolicy`) را روی حقوقش اعمال کند:
<div dir="ltr">

```c
typedef uint32_t (*RaisePolicyFn)(uint32_t currentSalary, uint8_t yearsExp);

typedef struct {
    uint32_t id;
    uint32_t salary;
    uint8_t yearsExperience;
    RaisePolicyFn raisePolicy;
} Employee;

bool applyRaiseToMostExperienced(Employee *employees, size_t count);
```

</div>
- **شرایط مرزی:** کنترل `employees == NULL || count == 0U` و بررسی `best->raisePolicy == NULL` پیش از صدا زدن.

### ب) تمرین‌های Callback و Polymorphism درایورها (`DriverOps`) (۵ تا ۸)

#### تمرین ۵ (مقدماتی - بارم ۳): پیمایش آرایه با Callback (`forEachInt`)
تابعی بنویسید که یک `IntVisitorFn` را همراه با `ctx` روی تک‌تک اعضای آرایه صدا بزند:
<div dir="ltr">

```c
typedef void (*IntVisitorFn)(int32_t *elem, void *ctx);
bool forEachInt(int32_t *arr, size_t size, IntVisitorFn visitor, void *ctx);
```

</div>
- **شرایط مرزی:** بررسی `arr == NULL || visitor == NULL` (در `size == 0U` با ورودی غیر `NULL` مقدار `true`).

#### تمرین ۶ (متوسط - بارم ۴): کنترل دما در چند اتاق + حالت شب (`RoomController`)
یک کنترلر تهویه چنداتاقه بسازید که وقتی `currentTempC > room->thresholdC` شد و `callbackEnabled == true` بود، Callback هشدار را صدا بزند؛ و با `setNightMode` بتوان اعلان اتاق خواب را خاموش/روشن کرد:
<div dir="ltr">

```c
typedef void (*TempAlertCallback)(const char *roomName, int16_t tempC, void *ctx);

typedef struct {
    const char *name;
    int16_t thresholdC;
    bool callbackEnabled;
    TempAlertCallback onOverThreshold;
    void *ctx;
} RoomController;

void roomCheckTemperature(const RoomController *room, int16_t currentTempC);
void setNightMode(RoomController *bedroom, bool nightEnabled);
```

</div>
- **شرایط مرزی:** وقتی `nightEnabled == true` شد، `bedroom->callbackEnabled = false`؛ چک `NULL` برای `room` و `onOverThreshold` و بدون هیچ `delay`.

#### تمرین ۷ (متوسط - بارم ۵): سنسور دوآستانه‌ای گلخانه (`DualThresholdSensor`)
سنسوری بسازید که دارای دو Callback مجزا برای کمتر از حد پایین (`reading < minLimit`) و بیشتر از حد بالا (`reading > maxLimit`) باشد:
<div dir="ltr">

```c
typedef void (*ThresholdCallback)(int16_t value, void *ctx);

typedef struct {
    int16_t minLimit;
    int16_t maxLimit;
    bool enabled;
    ThresholdCallback onLow;
    ThresholdCallback onHigh;
    void *ctx;
} DualThresholdSensor;

void dualSensorUpdate(const DualThresholdSensor *sensor, int16_t reading);
```

</div>
- **شرایط مرزی:** کنترل `sensor == NULL || !sensor->enabled`، چک `minLimit <= maxLimit` و چک `onLow != NULL` / `onHigh != NULL` پیش از فراخوانی.

#### تمرین ۸ (پیشرفته - بارم ۶): درایور نمایشگر چندریختی (`DisplayDevice` + `DisplayOps`)
الگوی `VTable` را برای یک نمایشگر با رابط `DisplayOps` پیاده‌سازی کنید و دو پیاده‌سازی (متنی عادی و حروف‌بزرگ در بافر `64` بایتی) را از طریق یک تابع مشترک `renderStatusBanner` برانید:
<div dir="ltr">

```c
typedef struct {
    bool (*init)(void *ctx);
    bool (*clear)(void *ctx);
    bool (*printText)(void *ctx, const char *text);
} DisplayOps;

typedef struct {
    const DisplayOps *ops;
    void *ctx;
} DisplayDevice;

#define DISPLAY_BUF_CAP 64U
typedef struct {
    char screen[DISPLAY_BUF_CAP];
    bool initialized;
} TextDisplayCtx;

bool textDisplayBind(DisplayDevice *dev, TextDisplayCtx *ctx);
bool upperDisplayBind(DisplayDevice *dev, TextDisplayCtx *ctx);
bool renderStatusBanner(DisplayDevice *dev, const char *bannerText);
```

</div>
- **شرایط مرزی:** صفر `malloc`؛ تابع `renderStatusBanner` اگر `dev == NULL || bannerText == NULL || dev->ops == NULL` یا هر کدام از متدهای `init`/`clear`/`printText` برابر `NULL` بودند با بازگرداندن `false` شکست را امن گزارش دهد؛ بافر `screen` همیشه با `'\0'` بسته شود.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] آناتومی `ReturnType (*ptr)(Args)` را بلدم و هر فراخوانی Function Pointer یا متد داخل `Ops` را پیش از اجرا با `!= NULL` چک می‌کنم.
- [ ] سیر تکامل `Property-Only (Semi-OOP)` ← `Callback + void *ctx (Behavior)` ← `DriverOps / VTable (Polymorphism)` برایم کاملاً جا افتاده است.
- [ ] جدول‌های `DriverOps` را با `static const` تعریف می‌کنم تا در Flash بمانند.

</div>
