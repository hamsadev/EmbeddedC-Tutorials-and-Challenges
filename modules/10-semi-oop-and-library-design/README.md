<div dir="rtl">

# ماژول ۱۰: مهندسی کتابخانه به سبک `Semi-OOP` (`App-First`)، الگوی ۲بیتی کلید و ۳ مدل مالکیت حافظه

## از صفحه سفید تا درایور صنعتی: کتابخانه را از کجا شروع کنیم؟

لایه `HAL` آماده‌ست و حالا می‌خوایم اولین کتابخانه‌های واقعی پروژه — درایور **`LED`** و درایور **`Key`** (دکمه فشاری) — رو از صفر طراحی کنیم. اینجاست که خیلی‌ها میرن مستقیم سراغ نوشتن کدهای تو در تو توی فایل `.c` و وسط راه می‌فهمن رابط توابعشون زشت شده، حالت‌های کلید با هم قاطی شدن، یا درایورشون فقط برای **یک** LED کار می‌کنه و برای LED دوم گیر می‌کنن!

توی مهندسی Embedded C، طراحی یه ماژول تمیز روی دو تا پایه سوار میشه:
1. **روش `App-First → .h → .c`:** به‌جای حدس‌زدن پیاده‌سازی، اول خودمون رو می‌ذاریم جای مصرف‌کننده کتابخانه توی `main`.
2. **سبک `Semi-OOP`:** توی C کلمه `class` نداریم، اما دقیقاً می‌تونیم داده‌ها (**Properties**) رو توی یه `struct` و عملیات روشون رو (**Methods**) توی توابعی بذاریم که اولین آرگومانشون `StructName *self` (یا `Led *led`) می‌گیرن!

---

## ۱. گام‌به‌گام طراحی `App-First → .h → .c` روی کتابخانه `LED`

### قدم اول: ساخت دو فایل هم‌نام و Header Guard
دو تا فایل `led.h` و `led.c` می‌سازیم و بالای `led.h` حتماً نگهبان `#ifndef LED_H` رو می‌ذاریم.

### قدم دوم: نوشتن کد مصرف توی `app` (`main.c`) قبل از نوشتن `.c`!
از خودمون می‌پرسیم: «اگه این کتابخانه الان آماده بود، دوست داشتم توی `main.c` چطوری باهاش کار کنم؟»

<div dir="ltr">

```c
/* کد فرضی در main.c (قبل از اینکه حتی یه خط از led.c رو نوشته باشیم!) */
Led statusLed;
HalGpioPin ledPin = {HAL_PORT_B, 5U};

ledInit(&statusLed, ledPin, false); /* activeLow = false */
ledOn(&statusLed);
ledToggle(&statusLed);
```

</div>

### قدم سوم: استخراج خودکار `Properties` و `Methods` توی [led.h](./examples/led.h)
فقط با نگاه کردن به همین ۴ خط توی `app`، کل ساختار و پروتوتایپ‌های `.h` خودبه‌خود درمیاد!
یه `Led` چه ویژگی‌هایی لازمه توی خودش نگه داره؟
- به کدوم پایه وصل شده؟ (`HalGpioPin gpio`)
- با `LOW` روشن میشه یا `HIGH`؟ (`bool activeLow`)
- الان روشنه یا خاموش؟ (`bool isOn`)
- قبلاً `Init` شده یا نه؟ (`bool initialized`)

<div dir="ltr">

```c
/* led.h */
typedef struct {
    HalGpioPin gpio;
    bool activeLow;
    bool isOn;
    bool initialized;
} Led;

bool ledInit(Led *led, HalGpioPin gpio, bool activeLow);
bool ledOn(Led *led);
bool ledOff(Led *led);
bool ledToggle(Led *led);
bool ledIsOn(const Led *led);
```

</div>

### قدم چهارم: پیاده‌سازی در [led.c](./examples/led.c)
حالا کد واقعی `led.c` رو ببینید — هیچ وابستگی‌ای به `<avr/io.h>` نداره و منطق `activeLow` رو هم گذاشتیم توی یه تابع کمکی کوچک (`static`) تا کد تکراری ننویسیم:

<div dir="ltr">

```c
static HalPinState mapLogicToPin(bool turnOn, bool activeLow) {
    bool pinHigh = activeLow ? !turnOn : turnOn;
    return pinHigh ? HAL_PIN_HIGH : HAL_PIN_LOW;
}

bool ledOn(Led *led) {
    if (led == NULL || !led->initialized) {
        return false;
    }
    led->isOn = true;
    return halGpioWrite(led->gpio, mapLogicToPin(true, led->activeLow));
}
```

</div>

---

## ۲. خواندن دکمه (`Key`): از الگوی ۲بیتی تا ماشین حالت ۵ وضعیتی

یه دکمه مکانیکی وقتی فشار داده میشه، مثل کلید ایدئال صفر و یک نیست؛ فنرهای داخلش برای ۵ تا ۲۰ میلی‌ثانیه بین `0` و `1` پرش می‌کنن (**Contact Bounce**)، و علاوه بر اون، کد ما نباید فقط بگه «الان دکمه پایینه» — باید بتونه **لحظه فشرده‌شدن (Edge)** و **لحظه رهاشدن** رو از نگه داشتن مداوم جدا کنه!

### الف) الگوی ۲بیتی (`2-Bit Shift Key Pattern`)
یه روش فوق‌العاده جمع‌وجور و کاربردی اینه که با نرخ منظم (مثلاً هر `10 ms` یا `20 ms`) وضعیت پایه رو بخونیم و بیت جدید (`activeBit` برابر `0` یا `1`) رو از سمت راست شیفت بدیم توی ۲ بیتِ کم‌ارزش یه بایت ([key_pool.c](./examples/key_pool.c)):

<div dir="ltr">

```c
keyState = (uint8_t)(((unsigned int)keyState << 1U) | activeBit) & 0x03U;
```

</div>

این ۲ بیت دقیقاً **وضعیت قبلی (`bit 1`)** و **وضعیت فعلی (`bit 0`)** رو نگه می‌داره؛ یعنی با **فقط یک متغیر ۲ بیتی** هر ۴ حالت سطح و لبه رو یکجا داریم:

<div dir="ltr">

```text
Previous bit | Current bit | keyState (2 bits) | Enum Value        | Meaning
-------------+-------------+-------------------+-------------------+---------------------------
     0       |      0      | 0b00 (0)          | KEY_BIT_RELEASED  | رهاشده پایدار
     0       |      1      | 0b01 (1)          | KEY_BIT_PRESSING  | لبه فشرده‌شدن (فقط 1 تیک!)
     1       |      1      | 0b11 (3)          | KEY_BIT_PRESSED   | فشرده پایدار
     1       |      0      | 0b10 (2)          | KEY_BIT_RELEASING | لبه رهاشدن (فقط 1 تیک!)
```

</div>

بیاید یه دنباله واقعی نمونه‌برداری رو تیک‌به‌تیک با هم دنبال کنیم تا ببینید چرا لبه فقط یه بار صادر میشه:

<div dir="ltr">

```text
Tick | Raw activeBit | (state << 1) | bit) & 0x03 | Returned KeyBitState
-----+---------------+---------------------------+----------------------
  0  |       0       | (00 << 1 | 0) & 11 = 00   | KEY_BIT_RELEASED  (00)
  1  |       1       | (00 << 1 | 1) & 11 = 01   | KEY_BIT_PRESSING  (01) <- واکنش فقط همین‌جا!
  2  |       1       | (01 << 1 | 1) & 11 = 11   | KEY_BIT_PRESSED   (11)
  3  |       1       | (11 << 1 | 1) & 11 = 11   | KEY_BIT_PRESSED   (11)
  4  |       0       | (11 << 1 | 0) & 11 = 10   | KEY_BIT_RELEASING (10) <- لبه رهاشدن!
  5  |       0       | (10 << 1 | 0) & 11 = 00   | KEY_BIT_RELEASED  (00)
```

</div>

### ب) کجا الگوی ۲بیتی کافی نیست؟ (ماشین حالت ۵ وضعیتی با تایمر `1 ms`)
وقتی به امکانات دقیق‌تری مثل زمان دیبانس قابل تنظیم (`debounceMs = 30U`) و تشخیص نگه داشتن طولانی (**`KEY_EVENT_LONG_PRESS`** روی `longPressMs = 300U`) نیاز داریم، میایم سراغ **ماشین حالت ۵ وضعیتی (`Finite State Machine`)** بدون حتی یه دونه `_delay_ms` ([key.h](./examples/key.h) و [key.c](./examples/key.c)):

<div dir="ltr">

```text
  [IDLE] --(pressed)--> [DEBOUNCE_PRESS] --(timer >= debounceMs)--> [PRESSED] (returns PRESS)
    ^                         |                                         |
    |                   (!pressed: noise!)                  (timer >= longPressMs)
    |                         v                                         v
  (timer >= debounceMs)    [IDLE]                                 [LONG_SENT] (returns LONG_PRESS)
    |                                                                   |
    +------------------ [DEBOUNCE_RELEASE] <---(!pressed)---------------+
```

</div>

توی قلب `keyProcess(Key *key, uint16_t elapsedMs)` توی [key.c](./examples/key.c) هیچ حلقه‌ای منتظر نمی‌مونه؛ توی هر دور `while(1)` فقط `elapsedMs` رو جمع می‌زنه با `key->timerMs` و سریع برمی‌گرده تا بقیه بخش‌های برنامه هم به کارشون برسن!

---

## ۳. سه مدل مالکیت حافظه در کتابخانه‌های C

موقع طراحی هر کتابخانه یه تصمیم معماری خیلی مهم داریم: **حافظه ساختار (`struct`) کجا زندگی کنه؟ توی `.c` یا بیرون پیش مصرف‌کننده؟** توی Embedded C سه تا الگوی اصلی داریم:

### مدل ۱: تک‌نمونه‌ای داخلی (`Single-Instance`)
وقتی توی کل برد فقط **یه دونه** از اون بخش داریم (مثلاً تنظیمات سیستم یا LCD اصلی):
- یه متغیر `static SystemConfig cfg;` توی `.c` مخفی می‌کنیم و توابع بدون گرفتن پوینتر شیء روی همون یه نمونه کار می‌کنن (`system_config.c` توی ماژول ۰۷).
- **مزیت:** خیلی ساده و بی‌دردسر.
- **محدودیت:** هیچ‌وقت نمی‌تونید دوتا نمونه مستقل بسازید!

### مدل ۲: چندنمونه‌ای با مالکیت فراخواننده (`External Multi-Instance`)
همون الگویی که توی [led.h](./examples/led.h) و [key.h](./examples/key.h) پیاده کردیم:
- کتابخانه هیچ آرایه‌ای توی خودش نگه نمی‌داره! مصرف‌کننده توی `main` هر چند تا بخواد می‌سازه (`Led redLed, greenLed;`) و آدرسشون (`&redLed`) رو میده به تابع.
- **مزیت:** صفر `malloc`، بدون محدودیت تعداد ثابت داخل `.c`، و کنترل کامل RAM دست طراح برنامه‌ست.

### مدل ۳: استخر داخلی کپسوله (`Internal-Pool Multi-Instance: Add + Index`)
الگوی پیاده‌شده توی [key_pool.h](./examples/key_pool.h) و [key_pool.c](./examples/key_pool.c):
- ساختار `PooledKey` اصلاً توی `.h` لو نمیره! آرایه `static PooledKey keyPool[KEY_POOL_CAPACITY]` و جدول‌های تبدیل ثابت `static const` کاملاً داخل `.c` قایم میشن.
- کاربر فقط یه کلید اضافه می‌کنه و یه **اندیس/شناسه عددی (`Index` / `Handle`)** تحویل می‌گیره:

<div dir="ltr">

```c
/* درون key_pool.c — کاملاً مخفی از فایل‌های دیگر */
static PooledKey keyPool[KEY_POOL_CAPACITY];
static size_t activeKeyCount = 0U;

/* جدول Lookup ثابت (توی STM32 خودکار میره توی Flash؛ توی AVR با PROGMEM) */
static const HalPinDir pullModeToHalDir[2] = {
    HAL_DIR_INPUT_PULLUP, /* KEY_PULL_UP */
    HAL_DIR_INPUT         /* KEY_PULL_DOWN */
};
```

</div>

<div dir="ltr">

```c
/* نحوه استفاده در main.c: کاربر هیچ دسترسی مستقیمی به فیلدهای داخلی نداره! */
size_t btnIdx = 0U;
keyPoolAdd(btnPin, KEY_PULL_UP, &btnIdx);
KeyBitState st = keyPoolSample(btnIdx);
```

</div>

| معیار مقایسه | Single-Instance | External Multi-Instance | Internal-Pool (`Add + Index`) |
|---|---|---|---|
| محل حافظه | `static` تکی در `.c` | دست Caller (`Led a, b;`) | آرایه `static` در `.c` |
| کپسوله‌سازی فیلدها | کامل | فیلدها در `.h` قابل مشاهده | کامل (فقط `size_t index` دیده میشه) |
| اسکن دسته‌جمعی (`PollAll`) | ندارد | حلقه دست Caller | خیلی تمیز داخل `.c` (`keyPoolSampleAll`) |

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (`GPIO_InitTypeDef`):**
> دقیقاً همین الگوی طراحی توی **STM32 HAL** هم دیده میشه: اول یه ساختار توصیف ویژگی (`GPIO_InitTypeDef`) پر میشه و میره توی `HAL_GPIO_Init(GPIOA, &cfg)`؛ و توی درایورهای کپسوله‌شده‌تر مثل DMA و تایمرها هم دقیقاً از همین جداول `static const` و حافظه استاتیک داخلی یا `Handle` استفاده میشه.

خروجی واقعی دمو برای هر دو روش External Multi-Instance و Internal-Pool + 2-bit Shift Key ([m10_library_design_demo.c](./examples/m10_library_design_demo.c)):

<!-- OUTPUT_START:m10_library_design_demo -->
<div dir="ltr">

```text
External Key PRESS   -> LED=ON
External Key RELEASE -> LED=ON
2-bit Pooled Key[0] sample 0 -> PRESSING(01)
2-bit Pooled Key[0] sample 1 -> PRESSED(11)
2-bit Pooled Key[0] sample 2 -> RELEASING(10)
2-bit Pooled Key[0] sample 3 -> RELEASED(00)
```

</div>
<!-- OUTPUT_END:m10_library_design_demo -->

---

## شبیه‌سازی زنده AVR با پروژه‌های **Wokwi** (تایمر `1 ms` بدون `_delay_ms`)

نسخه AVR هر دو کتابخانه `LED` و `Key` روی `ATmega328P` (با وقفه `Timer0` 1 ms بدون حتی یک خط `_delay_ms`) آماده اجرا توی VS Code و [Wokwi](https://wokwi.com/) هست:

- **پروژه LED:** [avr_led_main.c](./avr/avr_led_main.c) | [wokwi.toml](./avr/wokwi_led/wokwi.toml) | [diagram.json](./avr/wokwi_led/diagram.json)
- **پروژه Key + LED:** [avr_key_main.c](./avr/avr_key_main.c) | [wokwi.toml](./avr/wokwi_key/wokwi.toml) | [diagram.json](./avr/wokwi_key/diagram.json)

تا اینجا به ساختار کتابخونه‌هامون ویژگی (**Properties**) و متد (**Methods**) دادیم؛ اما هنوز یه عیب مونده: توی `main` خودمون مجبوریم هی بپرسیم `if (ev == KEY_EVENT_PRESS) ledToggle(&led)`. توی ماژول ۱۱ با **اشاره‌گر به تابع، `Callback` و `Polymorphism`** یاد می‌گیریم چطور به کتابخونه **رفتار (`Behavior`)** هم بدیم!

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **استفاده از `malloc` در کتابخانه‌های درایور (`keyPoolAdd` یا `ledInit`):** در سیستم‌های نهفته حافظه از طریق آرایه `static` یا ساختار متعلق به Caller تامین می‌شود.
> 2. **نداشتن چک `NULL` و `initialized`:** تمام متدهای `Led *` و `Key *` باید اول `self == NULL || !self->initialized` را چک کنند.
> 3. **خارج‌شدن `keyIndex` از محدوده `activeKeyCount`:** در مدل استخر داخلی همیشه `if (keyIndex >= activeKeyCount)` بررسی شود.
> 4. **گذاشتن `_delay_ms` یا `while` مسدودکننده inside `keyProcess`:** کتابخانه‌های غیرمسدودکننده فقط با `elapsedMs` جلو می‌روند.

---

## تمرین‌ها

### تمرین ۱ (متوسط - بارم ۴): چشمک‌زن غیرمسدودکننده برای `LED` (`ledBlinkProcess`)
ساختار `Led` را با افزودن فیلد `uint16_t blinkTimerMs;` گسترش دهید و تابع غیرمسدودکننده زیر را بنویسید:
<div dir="ltr">

```c
bool ledBlinkProcess(Led *led, uint16_t elapsedMs, uint16_t halfPeriodMs);
```

</div>
- **شرایط مرزی:** اگر `led == NULL || !led->initialized || halfPeriodMs == 0U` بود `false` برگرداند. با رسیدن `blinkTimerMs >= halfPeriodMs` وضعیت LED را `ledToggle` کند و باقیمانده زمان یا صفر را در `blinkTimerMs` نگه دارد؛ همچنین در `ledOn` و `ledOff` مقدار `blinkTimerMs` صفر شود.

### تمرین ۲ (پیشرفته - بارم ۵): تشخیص دوبار کلیک (`KEY_EVENT_DOUBLE_CLICK`)
ماشین حالت `Key` را با افزودن رویداد `KEY_EVENT_DOUBLE_CLICK` به `KeyEvent` و پارامتر `doubleClickWindowMs` گسترش دهید:
<div dir="ltr">

```c
typedef struct {
    HalGpioPin gpio;
    bool activeLow;
    uint16_t debounceMs;
    uint16_t longPressMs;
    uint16_t doubleClickWindowMs;
    uint16_t timerMs;
    uint16_t gapTimerMs;
    bool waitingSecondClick;
    KeyState state;
    bool initialized;
} Key;

bool keyInit(Key *key, HalGpioPin gpio, bool activeLow,
             uint16_t debounceMs, uint16_t longPressMs, uint16_t doubleClickWindowMs);
KeyEvent keyProcess(Key *key, uint16_t elapsedMs);
```

</div>
- **شرایط مرزی:** اگر کلید یک بار فشرده و رها شود، در بازه `doubleClickWindowMs` منتظر کلیک دوم بماند؛ اگر کلیک دوم داخل پنجره رخ داد `KEY_EVENT_DOUBLE_CLICK` برگرداند و بدون تداخل با Long Press کار کند (بدون هیچ `delay`).

### تمرین ۳ (متوسط - بارم ۴): طراحی کتابخانه کنترل موتور (`Motor` با سبک `App-First`)
بر اساس مدل External Multi-Instance، ماژول `motor.h` / `motor.c` را با ساختار و متدهای زیر بسازید:
<div dir="ltr">

```c
typedef enum {
    MOTOR_DIR_CW = 0,
    MOTOR_DIR_CCW
} MotorDirection;

typedef struct {
    HalGpioPin enablePin;
    HalGpioPin dirPin;
    uint8_t speedPercent;
    MotorDirection direction;
    bool initialized;
} Motor;

bool motorInit(Motor *self, HalGpioPin enablePin, HalGpioPin dirPin);
bool motorSetSpeed(Motor *self, uint8_t speedPercent);
bool motorSetDirection(Motor *self, MotorDirection dir);
```

</div>
- **شرایط مرزی:** بررسی `self == NULL` و `!self->initialized`؛ در `motorSetSpeed` رد کردن مقادیر بالای `100U` (`false`)، تنظیم `enablePin` (`HIGH` برای `speedPercent > 0U` و `LOW` برای `0U`)؛ در `motorSetDirection` بررسی معتبر بودن `dir` و نوشتن `HIGH`/`LOW` روی `dirPin`.

### تمرین ۴ (متوسط - بارم ۵): اسکن هم‌زمان استخر کلیدها (`keyPoolSampleAll`) با الگوی ۲بیتی
به ماژول `key_pool` (`SOL_KEY_POOL_CAPACITY = 4U`) تابعی اضافه کنید که تمام کلیدهای ثبت‌شده را در یک فراخوانی نمونه‌برداری کند و تعداد کلیدهایی که دقیقاً در همین تیک روی لبه فشرده‌شدن (`KEY_BIT_PRESSING`) قرار گرفته‌اند برگرداند:
<div dir="ltr">

```c
size_t keyPoolSampleAll(size_t *outPressingCount);
```

</div>
- **شرایط مرزی:** مقدار بازگشتی تعداد کل کلیدهای نمونه‌برداری‌شده (`activeKeyCount`) باشد و اگر `outPressingCount != NULL` بود تعداد کلیدهای در حالت `KEY_BIT_PRESSING` (`0b01`) را در آن بنویسد؛ آرایه `static` داخلی و جدول `static const` حفظ شود.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] می‌توانم برای هر سخت‌افزار جدید با روش `App-First` اول کد مصرف در `main` را بنویسم و سپس `struct` (Properties) و توابع `.h` (Methods) را استخراج کنم.
- [ ] دنباله ۲بیتی `((state << 1) | bit) & 0x03` (`00`/`01`/`11`/`10`) و دلیل نیاز به ماشین حالت ۵ وضعیتی برای دیبانس و Long Press را کامل می‌دانم.
- [ ] تفاوت ۳ مدل مالکیت حافظه (`Single-Instance`، `External Multi-Instance` و `Internal-Pool` با `static` و `static const`) را می‌شناسم.

</div>
