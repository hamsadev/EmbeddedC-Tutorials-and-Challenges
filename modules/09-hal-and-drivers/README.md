<div dir="rtl">

# ماژول ۰۹: لایه انتزاع سخت‌افزار (`HAL`) و کنترل پورتابل `GPIO`

## دو طراحی رقیب: جهنم `#ifdef` در برابر لایه انتزاع سخت‌افزار (`HAL`)

تا ماژول ۰۸ یاد گرفتیم با بیت‌ها بازی کنیم، کد رو ماژولار کنیم و با تایمر `1 ms` زمان بگیریم. حالا می‌خوایم پایه‌ها (`GPIO`) رو کنترل کنیم تا بتونیم یه رله یا LED رو روی `PB5` روشن و خاموش کنیم. اما اگه مستقیم توی منطق برنامه‌مون یا درایورها بنویسیم:

<div dir="ltr">

```c
/* طراحی شکننده و قفل‌شده به سخت‌افزار: */
#ifdef __AVR__
    DDRB |= (1U << 5U);
    PORTB |= (1U << 5U);
#elif defined(STM32F4)
    GPIOB->BSRR = (1UL << 5U);
#else
    simPortB |= (1U << 5U);
#endif
```

</div>

به محض اینکه پروژه‌تون بزرگ‌تر بشه و ده تا ماژول داشته باشید، همین سه تا `#ifdef` توی ده‌ها فایل تکرار میشن:
- دیگه نمی‌تونید منطق برنامه‌تون رو روی ویندوز بدون `<avr/io.h>` تست و دیباگ کنید.
- فردا که از **AVR** کوچ کنید به **STM32** یا حتی جای یه پایه رو روی برد عوض کنید، باید کل درایورهای بالا رو زیر و رو کنید.

راه‌حل تمیز و صنعتی اینه که کل جزئیات سخت‌افزار رو پشت یه **قرارداد ثابت (`hal_gpio.h`)** قایم کنیم و برای هر تراشه یه فایل `.c` جدا بنویسیم — طوری که لایه‌های بالا **حتی یه دونه `#ifdef`** هم نبینن!

---

## ۱. آناتومی رجیسترهای GPIO روی AVR در برابر STM32

قبل از اینکه `HAL` رو طراحی کنیم، باید ببینیم سخت‌افزار واقعی پشت صحنه چطور پایه رو می‌خونه و می‌نویسه. توی میکروکنترلر **ATmega328P (AVR)** هر پورت (`B`, `C`, `D`) سه تا رجیستر ۸ بیتی داره که توی حافظه دقیقاً پشت سر هم نشستن:

| آفست آدرس (`+0`, `+1`, `+2`) | رجیستر | کارش چیه؟ |
|---|---|---|
| `+0` (اولین بایت) | `PINx` | خوندن وضعیت واقعی ولتاژ روی پایه‌ها (و توی AVR با نوشتن `1` روش، پایه Toggle سخت‌افزاری میشه!) |
| `+1` (دومین بایت) | `DDRx` | جهت پایه: `0` = ورودی (`Input`)، `1` = خروجی (`Output`) |
| `+2` (سومین بایت) | `PORTx` | وقتی خروجیه: سطح ولتاژ (`0`/`1`)؛ وقتی ورودیه: روشن/خاموش کردن مقاومت Pull-Up داخلی! |

جدول وضعیت‌های الکتریکی یک پایه توی AVR:

| `DDRx` بیت | `PORTx` بیت | حالت الکتریکی پایه | کی به درد می‌خوره؟ |
|---|---|---|---|
| `0` | `0` | ورودی شناور (`Input High-Z`) | اتصال به خروجی دیجیتال بیرونی یا کلید با مقاومت Pull-Down |
| `0` | `1` | ورودی با **`Pull-Up` داخلی** | کلید وصل‌شده به زمین (`Active-Low`) بدون نیاز به مقاومت بیرونی! |
| `1` | `0` | خروجی `LOW` (`0 V`) | خاموش کردن LED (توی حالت Active-High) |
| `1` | `1` | خروجی `HIGH` (`5 V`) | روشن کردن LED یا راه انداختن ترانزیستور |

---

## ۲. معماری `HAL` و نگاشت بلوک رجیستر با `volatile GpioPort *`

این هرم معماری تمام ماژول‌های `09` تا `12` رو از سخت‌افزار جدا می‌کنه:

<div dir="ltr">

```text
+-------------------------------------------------------------------+
|            Upper Libraries & App (LED, Key, Main Loop)            | <-- بدون <avr/io.h>
+-------------------------------------------------------------------+     بدون #ifdef WIN32/__AVR__
|                    HAL Interface (hal_gpio.h)                     |
+-----------------------+-------------------------+-----------------+
| hal_gpio_win.c (Host) | hal_gpio_avr.c (AVR 8b) | hal_gpio_stm32  | <-- لایه وابسته به پلتفرم
| simPorts[3] in RAM    | PINx/DDRx/PORTx (3B)    | GPIOx->BSRR/ODR |
+-----------------------+-------------------------+-----------------+
```

</div>

### دو تا روش برای دسترسی به رجیسترهای MMIO روی AVR
1. **اشاره‌گر مستقیم به یه رجیستر (`volatile uint8_t *`):**
   `volatile uint8_t *portB = &PORTB; *portB |= (1U << 5U);` (ساده برای یه رجیستر، ولی اگه چند تا پورت داشته باشید باید آدرس هر کدوم رو جدا نگه دارید).
2. **ساختار نگاشت‌شده روی بلوک پورت (`volatile GpioPort *`):**
   چون `PINx`، `DDRx` و `PORTx` دقیقاً توی ۳ بایت متوالی پشت سر هم قرار گرفتن، می‌تونیم یه `struct` هم‌شکلشون بسازیم و با **`_Static_assert`** همون لحظه کامپایل خیالمون رو راحت کنیم که هیچ بایت Padding اضافه نشده ([hal_gpio.h](./examples/hal_gpio.h)):

<div dir="ltr">

```c
typedef enum {
    HAL_PORT_B = 0,
    HAL_PORT_C,
    HAL_PORT_D,
    HAL_PORT_COUNT
} HalPort;

typedef enum {
    HAL_DIR_INPUT = 0,
    HAL_DIR_INPUT_PULLUP,
    HAL_DIR_OUTPUT
} HalPinDir;

typedef enum {
    HAL_PIN_LOW = 0,
    HAL_PIN_HIGH = 1
} HalPinState;

/* چیدمان دقیق مطابق حافظه MMIO در ATmega328P */
typedef struct {
    volatile uint8_t pin;   /* آدرس +0 */
    volatile uint8_t ddr;   /* آدرس +1 */
    volatile uint8_t port;  /* آدرس +2 */
} GpioPort;

_Static_assert(sizeof(GpioPort) == 3U, "GpioPort register block must be 3 contiguous bytes");

typedef struct {
    HalPort port;
    uint8_t pinNumber; /* 0..7 */
} HalGpioPin;
```

</div>

---

## ۳. مقایسه خط‌به‌خط پیاده‌سازی `AVR` در برابر شبیه‌ساز `Host`

ببینید چطور دو تا فایل [hal_gpio_avr.c](./examples/hal_gpio_avr.c) و [hal_gpio_win.c](./examples/hal_gpio_win.c) دقیقاً همون توابع `hal_gpio.h` رو پیاده می‌کنن:

<div dir="ltr">

```c
/* در hal_gpio_avr.c: اتصال مستقیم به آدرس سخت‌افزاری میکروکنترلر */
static volatile GpioPort *getAvrPortBlock(HalPort port) {
    switch (port) {
        case HAL_PORT_B: return (volatile GpioPort *)(&PINB);
        case HAL_PORT_C: return (volatile GpioPort *)(&PINC);
        case HAL_PORT_D: return (volatile GpioPort *)(&PIND);
        default:         return NULL;
    }
}

/* در hal_gpio_win.c: همان ساختار GpioPort شبیه‌سازی‌شده در آرایه‌ای از RAM! */
static GpioPort simPorts[HAL_PORT_COUNT];

static volatile GpioPort *getPortBlock(HalPort port) {
    if ((uint8_t)port >= (uint8_t)HAL_PORT_COUNT) {
        return NULL;
    }
    return &simPorts[port];
}
```

</div>

حالا توابع `halGpioInit` و `halGpioToggle` رو توی نسخه AVR ببینید:

<div dir="ltr">

```c
bool halGpioInit(HalGpioPin pinCfg, HalPinDir dir) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return false;
    }
    uint8_t mask = (uint8_t)(1U << pinCfg.pinNumber);

    if (dir == HAL_DIR_OUTPUT) {
        regs->ddr |= mask;
    } else if (dir == HAL_DIR_INPUT_PULLUP) {
        regs->ddr &= (uint8_t)(~mask);
        regs->port |= mask;
    } else {
        regs->ddr &= (uint8_t)(~mask);
        regs->port &= (uint8_t)(~mask);
    }
    return true;
}

bool halGpioToggle(HalGpioPin pinCfg) {
    if (!isPinValid(pinCfg)) {
        return false;
    }
    volatile GpioPort *regs = getAvrPortBlock(pinCfg.port);
    if (regs == NULL) {
        return false;
    }
    /* در ATmega328P نوشتن 1 توی رجیستر PINx پایه متناظر PORTx رو اتمیک Toggle می‌کنه! */
    regs->pin = (uint8_t)(1U << pinCfg.pinNumber);
    return true;
}
```

</div>

به ظرافت خط `regs->pin = mask;` توی `halGpioToggle` دقت کنید: توی دیتاشیت ATmega328P، اگه روی بیت `n` از رجیستر `PINx` عدد `1` بنویسید (بدون Read-Modify-Write!)، سخت‌افزار خودش خروجی `PORTx` رو برعکس می‌کنه. و توی نسخه شبیه‌ساز Host (`hal_gpio_win.c`) کنار این‌ها چند تا تابع کمکی تست هم گذاشتیم (`halGpioWinSetExternalInput` و `halGpioWinInspectOutput`) تا توی تست‌های واحد روی کامپیوتر بتونیم فشرده‌شدن دکمه یا روشن‌شدن LED رو شبیه‌سازی و چک کنیم!

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (`GPIO_TypeDef` و رجیستر `BSRR`):**
> دقیقاً همین الگوی `GpioPort *` توی کتابخانه استاندارد CMSIS برای **STM32** با یه ساختار ۳۲ بیتی به اسم `GPIO_TypeDef` پیاده شده:
> - `MODER` (تعیین مد Input / Output برای هر پایه در ۲ بیت)
> - `PUPDR` (تنظیم Pull-Up / Pull-Down)
> - `IDR` (خواندن ورودی — معادل `PINx`)
> - `ODR` (خواندن/نوشتن خروجی — معادل `PORTx`)
> - `BSRR` (ست و ریست اتمیک با یک نوشتن ۳۲ بیتی)
>
> اگه فردا بخواید پروژه رو ببرید روی STM32، کافیه فقط یه فایل سوم به اسم `hal_gpio_stm32.c` بنویسید که توی `halGpioWrite()` بنویسه:
> `gpioPort->BSRR = (state == HAL_PIN_HIGH) ? (1UL << pin) : (1UL << (pin + 16U));`
> اون وقت تمام کتابخانه‌های ماژول ۱۰ تا ۱۲ **بدون تغییر حتی یه خط کد** روی STM32 هم اجرا میشن!

خروجی واقعی دمو روی Host ([m09_hal_gpio_demo.c](./examples/m09_hal_gpio_demo.c)):

<!-- OUTPUT_START:m09_hal_gpio_demo -->
<div dir="ltr">

```text
HAL PB5 after write HIGH -> 1
HAL PB5 after toggle     -> 0
HAL PD2 input read       -> LOW (pressed)
```

</div>
<!-- OUTPUT_END:m09_hal_gpio_demo -->

---

## شبیه‌سازی زنده AVR با پروژه **Wokwi**

برای اینکه همین `hal_gpio_avr.c` رو مستقیم روی برد Arduino Uno (`ATmega328P`) توی VS Code یا [Wokwi](https://wokwi.com/) ببینید و تست کنید:

- **پروژه GPIO:** [avr_gpio_main.c](./avr/avr_gpio_main.c) | [wokwi.toml](./avr/wokwi_gpio/wokwi.toml) | [diagram.json](./avr/wokwi_gpio/diagram.json)

خروجی شبیه‌سازی‌شده تست رجیستر GPIO روی AVR ([avr_gpio_main.c](./avr/avr_gpio_main.c) در `simavr`):

<!-- OUTPUT_START:avr_m09_gpio -->
<div dir="ltr">

```text
AVR GPIO: PORTB=0x30
```

</div>
<!-- OUTPUT_END:avr_m09_gpio -->

حالا که یه `HAL` تمیز، پورتابل و قابل تست داریم، توی ماژول ۱۰ روی همین پایه میریم سراغ طراحی کتابخانه‌های واقعی `LED` و `Key` با روش `App-First` و `Semi-OOP`!

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **آوردن `#ifdef __AVR__` یا `#ifdef STM32` داخل لایه‌های بالا:** کدهای وابسته به تراشه فقط داخل `hal_gpio_*.c` قرار می‌گیرند.
> 2. **فراموش‌کردن کست `(uint8_t)(~mask)`:** در C عبارت `~mask` به `int` ارتقا می‌یابد و زیر `-Wconversion` خطا می‌دهد.
> 3. **نبود `_Static_assert` روی ساختار نگاشت رجیستر:** اگر کسی سهواً نوع یا ترتیب فیلدهای `GpioPort` را تغییر دهد، باید در همان زمان کامپایل متوقف شود.
> 4. **عدم اعتبارسنجی پورت و پایه (`pinNumber >= 8U`):** همیشه پیش از شیفت `1U << pinCfg.pinNumber` محدوده `pinNumber < 8U` و `port < HAL_PORT_COUNT` را چک کنید.

---

## تمرین‌ها

> تمام توابع به فایل قرارداد `hal_gpio.h` اضافه می‌شوند و باید روی هر دو پیاده‌سازی `hal_gpio_win.c` (به همراه تست واحد Host) و ساختار `AVR` بدون `#ifdef` در فایل تست کار کنند.

### تمرین ۱ (متوسط - بارم ۴): تنظیم هم‌زمان ماسک یک پورت (`halGpioConfigurePort`)
تابعی بنویسید که تمام پایه‌های مشخص‌شده در `pinMask` (هر بیتی که `1` است) از پورت `port` را هم‌زمان به جهت `dir` تنظیم کند، بدون اینکه به پایه‌های خارج از `pinMask` دست بزند:
<div dir="ltr">

```c
bool halGpioConfigurePort(HalPort port, uint8_t pinMask, HalPinDir dir);
```

</div>
- **شرایط مرزی:** اگر `port >= HAL_PORT_COUNT` یا `dir` نامعتبر بود `false` برگرداند. برای `HAL_DIR_OUTPUT`: `regs->ddr |= pinMask`؛ برای `HAL_DIR_INPUT_PULLUP`: صفرکردن بیت‌های `ddr` و یک‌کردن بیت‌های `port` (و در شبیه‌ساز ویندوز یک‌کردن بیت‌های `pin`)؛ برای `HAL_DIR_INPUT`: صفرکردن بیت‌های هر دو.

### تمرین ۲ (مقدماتی - بارم ۳): خواندن هم‌زمان تمام ۸ پایه یک پورت (`halGpioReadPort`)
تابعی بنویسید که بایت ۸ بیتی وضعیت واقعی پورت (`regs->pin`؛ و در شبیه‌ساز Host بایت ورودی `pin` یا خروجی مطابق طراحی) را در `*outPortValue` قرار دهد:
<div dir="ltr">

```c
bool halGpioReadPort(HalPort port, uint8_t *outPortValue);
```

</div>
- **شرایط مرزی:** بررسی `outPortValue == NULL` و نامعتبر بودن `port` (`>= HAL_PORT_COUNT`) با بازگشت `false`.

### تمرین ۳ (متوسط - بارم ۴): نوشتن انتخابی با ماسک (`halGpioWriteMasked`)
تابعی بنویسید که فقط بیت‌های مشخص‌شده در `pinMask` از رجیستر `port` را برابر با بیت‌های متناظر در `valueBits` قرار دهد و سایر پایه‌های همان پورت را دست‌نخورده نگه دارد:
<div dir="ltr">

```c
bool halGpioWriteMasked(HalPort port, uint8_t pinMask, uint8_t valueBits);
```

</div>
- **فرمول امن و شرایط مرزی:** پیاده‌سازی دقیق:
  `regs->port = (uint8_t)((regs->port & (uint8_t)(~pinMask)) | (valueBits & pinMask));`
  اگر `port >= HAL_PORT_COUNT` بود `false` برگرداند.

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] فایل `main` و کتابخانه‌های بالاتر هیچ `#include <avr/io.h>` یا `#ifdef` سخت‌افزاری ندارند.
- [ ] چیدمان دقیق `PINx`/`DDRx`/`PORTx` روی AVR و معادل‌های ۳۲ بیتی `GPIO_TypeDef` و `BSRR` در STM32 را می‌شناسم.
- [ ] ساختار `GpioPort` دارای فیلدهای `volatile` و `_Static_assert(sizeof(GpioPort) == 3U, ...)` است.
- [ ] تمام توابع `HAL` مرز پورت (`< HAL_PORT_COUNT`) و پایه (`< 8U`) را پیش از دسترسی بررسی می‌کنند.

</div>
