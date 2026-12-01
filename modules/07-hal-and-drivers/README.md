<div dir="rtl">

# ماژول ۰۷: انتزاع سخت‌افزار (`HAL`)، کنترل `GPIO` و کتابخانه‌های ماژولار `LED` و `Key`

## خب دوستان، چطور کدی بنویسیم که هم روی ویندوز تست بشه و هم روی AVR کار کنه؟

فرض کنید یه درایور `LED` و یه درایور دکمه (`Key`) نوشتید، اما وسط کدشون مستقیم نوشتید `PORTB |= (1U << 5)` و `PIND & (1U << 2)`! اینجا دقیقاً سه تا مشکل گیرتون میندازه:
- دیگه نمی‌تونید منطق دکمه رو روی ویندوز تست و دیباگ کنید.
- فردا که پایه یا میکروکنترلر عوض بشه، باید برید توی کد تمام درایورها دستکاری کنید.
- اگه هم وسط درایورها پر از `#ifdef __AVR__` و `#ifdef WIN32` بگذارید، کد خیلی زود شلوغ و شکننده میشه.

یه مشکل بزرگ دیگه هم توی کار با دکمه‌ها داریم: دکمه‌های مکانیکی موقع فشرده شدن چند میلی‌ثانیه لرزش (`Bounce`) دارن. اگه برای حذف این لرزش بیاید و `delay_ms(30)` بگذارید، کل پردازنده توی اون ۳۰ میلی‌ثانیه قفل میشه و بقیه کارهای سیستم (مثل نمایشگر یا UART) می‌خوابه!

---

## ۱. لایه‌بندی و طراحی `HAL` (بدون حتی یک `#ifdef` توی لایه‌های بالا)

راه‌حل تمیز و صنعتی اینه که جزئیات سخت‌افزار رو پشت یک رابط ثابت ([hal_gpio.h](./examples/hal_gpio.h)) قایم کنیم و براش دو تا پیاده‌سازی هم‌شکل بنویسیم: یکی برای شبیه‌سازی روی ویندوز ([hal_gpio_win.c](./examples/hal_gpio_win.c)) و یکی برای رجیسترهای واقعی ATmega328P ([hal_gpio_avr.c](./examples/hal_gpio_avr.c)):

<div dir="ltr">

```text
+-------------------------------------------------------+
|              Application (main / demo)                |
+---------------------------+---------------------------+
|     LED Driver (led.c)    |   Key State Machine (key.c)|  <-- مستقل از سخت‌افزار
+---------------------------+---------------------------+      بدون #ifdef WIN32 / __AVR__
|              HAL Interface (hal_gpio.h)               |
+---------------------------+---------------------------+
|  hal_gpio_win.c (Host)    |  hal_gpio_avr.c (AVR)     |  <-- لایه وابسته به پلتفرم
|  simPorts[3] in RAM       |  PINB/DDRB/PORTB MMIO     |
+---------------------------+---------------------------+
```

</div>

### دو تا روش برای کار با رجیسترهای GPIO روی AVR
1. **اشاره‌گر مستقیم به یه رجیستر (`volatile uint8_t *`):**
   `volatile uint8_t *portB = &PORTB; *portB |= (1U << 5U);`
2. **ساختار نگاشت‌شده روی بلوک پورت (`volatile GpioPort *`):**
   توی ATmega328P برای هر پورت سه تا رجیستر `PINx`، `DDRx` و `PORTx` دقیقاً پشت سر هم توی حافظه نشستن. پس با تعریف یه `GpioPort` و چک کردن اندازه‌اش موقع کامپایل با `_Static_assert` می‌تونیم تمام پورت‌ها رو یکدست کنترل کنیم:

<div dir="ltr">

```c
typedef struct {
    volatile uint8_t pin;
    volatile uint8_t ddr;
    volatile uint8_t port;
} GpioPort;

_Static_assert(sizeof(GpioPort) == 3U, "GpioPort register block must be 3 contiguous bytes");
```

</div>

---

## ۲. درایورهای ماژولار `LED` و ماشین حالت غیرمسدودکننده `Key`

اینجا از هر دو چیز که توی ماژول‌های قبل یاد گرفتیم استفاده می‌کنیم (`struct`، `const *`، `static`، `volatile`):
- **کتابخانه `LED` ([led.h](./examples/led.h) / [led.c](./examples/led.c)):**
  - وضعیت هر LED توی یه ساختار `Led` پیش خودِ فراخواننده نگه داشته میشه (یعنی می‌تونید هر تعداد LED بخواید بسازید، بدون حتی یک بایت `malloc`).
  - از `activeLow` پشتیبانی می‌کنه و قبل از هر کاری `NULL` و `initialized` بودن رو چک می‌کنه.
- **کتابخانه `Key` ([key.h](./examples/key.h) / [key.c](./examples/key.c)):**
  - به‌جای `delay` قفل‌کننده، توی هر تیک زمان سپری‌شده (`elapsedMs`) رو می‌گیره و یه ماشین حالت ۵ وضعیتی رو جلو می‌بره تا لرزش دکمه رو فیلتر کنه و رویدادهای `KEY_EVENT_PRESS`، `KEY_EVENT_LONG_PRESS` و `KEY_EVENT_RELEASE` رو بده بیرون:

<div dir="ltr">

```text
  [IDLE] --(pressed)--> [DEBOUNCE_PRESS] --(t >= debounceMs)--> [PRESSED] (emit PRESS)
    ^                         |                                    |    |
    |---(glitch/released)-----+                 (t >= longPressMs) |    | (released)
                                                       v           |    v
                                                  [LONG_SENT]      | [DEBOUNCE_RELEASE]
                                                       |           |    |
                                                       +--(rel.)---+    +--(t >= debounceMs)--> [IDLE] (emit RELEASE)
```

</div>

خروجی واقعی اجرای همین درایورها روی شبیه‌ساز ویندوز ([m07_hal_led_key_demo.c](./examples/m07_hal_led_key_demo.c)):

<!-- OUTPUT_START:m07_hal_led_key_demo -->
<div dir="ltr">

```text
Tick  7 (t= 70 ms): Key=PRESS | LED=ON
Tick 11 (t=110 ms): Key=RELEASE | LED=ON
```

</div>
<!-- OUTPUT_END:m07_hal_led_key_demo -->

دقت کنید توی مثال بالا، `main` خودش خروجی `keyProcess` رو می‌خونه و دستی `ledToggle` رو صدا می‌زنه. اما اگه بخوایم دکمه بتونه بدون وابستگی به LED هر واکنشی (چراغ، بوق، منو) رو خودش خبر کنه، توی ماژول بعدی میریم سراغ **اشاره‌گر به تابع (`Callback`)**!

---

## شبیه‌سازی زنده AVR با پروژه‌های **Wokwi**

برای اینکه همین درایورها رو مستقیم روی Arduino Uno (ATmega328P) توی VS Code یا [Wokwi](https://wokwi.com/) ببینید و تست کنید، این پروژه‌ها آماده‌اند:

- **پروژه GPIO:** [avr_gpio_main.c](./avr/avr_gpio_main.c) | [wokwi.toml](./avr/wokwi_gpio/wokwi.toml) | [diagram.json](./avr/wokwi_gpio/diagram.json)
- **پروژه LED:** [avr_led_main.c](./avr/avr_led_main.c) | [wokwi.toml](./avr/wokwi_led/wokwi.toml) | [diagram.json](./avr/wokwi_led/diagram.json)
- **پروژه Key + LED:** [avr_key_main.c](./avr/avr_key_main.c) | [wokwi.toml](./avr/wokwi_key/wokwi.toml) | [diagram.json](./avr/wokwi_key/diagram.json)

خروجی شبیه‌سازی‌شده تست رجیستر GPIO روی AVR ([avr_gpio_main.c](./avr/avr_gpio_main.c) در `simavr`):

<!-- OUTPUT_START:avr_m07_gpio -->
<div dir="ltr">

```text
AVR GPIO: PORTB=0x30
```

</div>
<!-- OUTPUT_END:avr_m07_gpio -->

---

## اشتباهات رایج

> [!CAUTION]
> 1. **آوردن `#ifdef __AVR__` داخل `led.c` یا `key.c`:** جای کدهای سخت‌افزاری فقط در `hal_gpio_*.c` است.
> 2. **فراموش کردن کست `(uint8_t)(~mask)`:** در C عبارت `~mask` به `int` تبدیل می‌شود و زیر `-Wconversion` خطا می‌دهد.
> 3. **عدم بررسی `initialized` و `NULL`:** فراخوانی `ledToggle` روی ساختار مقداردهی‌نشده نباید پورت تصادفی را دستکاری کند.
> 4. **استفاده از `delay` داخل `keyProcess`:** هرگز پردازنده را متوقف نکنید؛ فقط شمارنده `timerMs` را جلو ببرید.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **توسعه HAL با `halGpioConfigurePort`:** افزودن تابعی برای تنظیم هم‌زمان ماسک ۸ بیتی یک پورت در هر دو بک‌اند `win` و `avr`. | کنترل محدوده `HalPort` بدون `#ifdef` در فایل تست. | ۳ |
| **۲** | **چشمک‌زن غیرمسدودکننده برای `LED` (`ledBlinkProcess`):** تغییر وضعیت LED بر اساس `elapsedMs` و دوره `halfPeriodMs` بدون هیچ `delay`. | پشتیبانی از چند LED با سرعت‌های متفاوت و صفر شدن تایمر در `ledOff()`. | ۴ |
| **۳** | **تشخیص دوبار کلیک (`KEY_EVENT_DOUBLE_CLICK`):** گسترش ماشین حالت `Key` با بازه `doubleClickWindowMs`. | بدون تاخیر مسدودکننده و بدون تداخل با تک‌کلیک عادی. | ۵ |
| **۴** | **ساختار کنترل موتور (`Motor` بدون `malloc`):** تعریف `Motor` با پین‌های فعال‌سازی/جهت و توابع `motorInit`, `motorSetSpeed`, `motorSetDirection` با دریافت `Motor *self`. | تمام نمونه‌ها متعلق به فراخواننده باشند و `self != NULL` چک شود. | ۴ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] فایل‌های `led.c`، `key.c` و `main` هیچ وابستگی مستقیمی به `<avr/io.h>` یا ویندوز ندارند.
- [ ] ساختار `GpioPort` دارای فیلدهای `volatile` و `_Static_assert` است.
- [ ] تمام درایورها بدون `malloc` کار می‌کنند و ورودی `NULL` را رد می‌کنند.

</div>
