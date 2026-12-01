<div dir="rtl">

# ماژول ۰۹: لایه انتزاع سخت‌افزار (`HAL`) و کنترل پورتابل `GPIO`

## خب دوستان، چطور کد برنامه‌مون رو از رجیسترهای سخت‌افزار جدا کنیم؟

تا ماژول ۰۸ یاد گرفتیم با بیت‌ها بازی کنیم، کد رو ماژولار کنیم و با تایمر `1 ms` زمان بگیریم. حالا می‌خوایم پایه‌ها (`GPIO`) رو کنترل کنیم تا بتونیم کتابخانه‌های واقعی مثل درایور `LED` و `Key` بسازیم. اما اگه مستقیم توی کد درایورهامون بنویسیم `PORTB |= (1U << 5)` و `PIND & (1U << 2)`:
- دیگه نمی‌تونیم منطق برنامه‌مون رو روی ویندوز تست و دیباگ کنیم!
- فردا که از **AVR** کوچ کنیم به **STM32** یا فقط پایه رو عوض کنیم، باید کل کد کتابخانه‌ها رو زیر و رو کنیم.
- اگه هم وسط کد پر از `#ifdef __AVR__` و `#ifdef STM32` بگذاریم، کد خیلی سریع کثیف و شکننده میشه.

---

## ۱. لایه‌بندی و طراحی `HAL` (بدون حتی یک `#ifdef` توی لایه‌های بالا)

راه‌حل تمیز و صنعتی اینه که جزئیات سخت‌افزار رو پشت یک رابط ثابت ([hal_gpio.h](./examples/hal_gpio.h)) قایم کنیم و براش بک‌اندهای هم‌شکل بنویسیم: یکی برای شبیه‌سازی روی Host ([hal_gpio_win.c](./examples/hal_gpio_win.c)) و یکی برای رجیسترهای واقعی ATmega328P ([hal_gpio_avr.c](./examples/hal_gpio_avr.c)):

<div dir="ltr">

```text
+-------------------------------------------------------------------+
|            Upper Libraries & App (LED, Key, Main Loop)            | <-- مستقل از سخت‌افزار
+-------------------------------------------------------------------+     بدون #ifdef WIN32/__AVR__
|                    HAL Interface (hal_gpio.h)                     |
+-----------------------+-------------------------+-----------------+
| hal_gpio_win.c (Host) | hal_gpio_avr.c (AVR 8b) | hal_gpio_stm32  | <-- لایه وابسته به پلتفرم
| simPorts[3] in RAM    | PINx/DDRx/PORTx (3B)    | GPIOx->BSRR/ODR |
+-----------------------+-------------------------+-----------------+
```

</div>

### دو تا روش برای کار با رجیسترهای GPIO روی AVR (و مقایسه با STM32)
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

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (ساختار `GPIO_TypeDef` و رجیستر `BSRR`):**
> توی CMSIS برای STM32 دقیقاً همین الگوی `GpioPort *` با یک ساختار ۳۲ بیتی (`GPIO_TypeDef`) پیاده شده: `MODER` (مد پایه)، `IDR` (ورودی)، `ODR` (خروجی) و `BSRR` (ست/ریست اتمیک)! کافیست یک فایل سوم به اسم `hal_gpio_stm32.c` بنویسید که درون `halGpioWrite()` بنویسد `gpioPort->BSRR = (state == HAL_PIN_HIGH) ? (1UL << pin) : (1UL << (pin + 16U));` — اون وقت تمام کتابخانه‌های ماژول ۱۰ به بعد **بدون تغییر حتی یک خط کد** روی STM32 هم اجرا میشن!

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

برای اینکه همین `hal_gpio_avr.c` رو مستقیم روی Arduino Uno (ATmega328P) توی VS Code یا [Wokwi](https://wokwi.com/) ببینید و تست کنید، پروژه زیر آماده شده است:

- **پروژه GPIO:** [avr_gpio_main.c](./avr/avr_gpio_main.c) | [wokwi.toml](./avr/wokwi_gpio/wokwi.toml) | [diagram.json](./avr/wokwi_gpio/diagram.json)

خروجی شبیه‌سازی‌شده تست رجیستر GPIO روی AVR ([avr_gpio_main.c](./avr/avr_gpio_main.c) در `simavr`):

<!-- OUTPUT_START:avr_m09_gpio -->
<div dir="ltr">

```text
AVR GPIO: PORTB=0x30
```

</div>
<!-- OUTPUT_END:avr_m09_gpio -->

حالا که `HAL` تمیز و پورتابلمون آماده شد، توی ماژول ۱۰ یاد می‌گیریم چطور روی همین `HAL` کتابخانه‌های واقعی `LED` و `Key` رو با روش `App-First` و `Semi-OOP` طراحی کنیم!

---

## اشتباهات رایج

> [!CAUTION]
> 1. **آوردن `#ifdef __AVR__` یا `#ifdef STM32` داخل لایه‌های بالا:** جای کدهای وابسته به میکروکنترلر فقط داخل `hal_gpio_*.c` است.
> 2. **فراموش کردن کست `(uint8_t)(~mask)`:** در C عبارت `~mask` به `int` تبدیل می‌شود و زیر `-Wconversion` خطا می‌دهد.
> 3. **نبود `_Static_assert` روی ساختار رجیستری:** اگر کسی ترتیب فیلدهای `GpioPort` یا سایز آن را اشتباهاً تغییر دهد، کامپایلر باید همان لحظه متوقف شود.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **توسعه HAL با `halGpioConfigurePort`:** افزودن تابعی برای تنظیم هم‌زمان ماسک ۸ بیتی یک پورت در هر دو بک‌اند `win` و `avr`. | کنترل محدوده `HalPort` بدون `#ifdef` در فایل تست. | ۴ |
| **۲** | **خواندن کامل یک پورت (`halGpioReadPort`):** `bool halGpioReadPort(HalPort port, uint8_t *outPortValue);` برای خواندن هم‌زمان ۸ پایه یک پورت. | بررسی `outPortValue == NULL` و نامعتبر بودن `port`. | ۳ |
| **۳** | **نوشتن ماسک‌شده پورت (`halGpioWriteMasked`):** `bool halGpioWriteMasked(HalPort port, uint8_t pinMask, uint8_t valueBits);` برای تغییر هم‌زمان چند پایه بدون دست‌زدن به پایه‌های خارج از ماسک. | پیاده‌سازی فرمول `(regs->port & (uint8_t)(~pinMask)) \| (valueBits & pinMask)`. | ۴ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] فایل `main` و درایورهای لایه بالا هیچ وابستگی مستقیمی به `<avr/io.h>`، CMSIS یا ویندوز ندارند.
- [ ] ساختار `GpioPort` دارای فیلدهای `volatile` و `_Static_assert` است و معادل `GPIOx->BSRR` در STM32 را می‌شناسم.
- [ ] تمام توابع `HAL` ورودی نامعتبر پورت/پین (`port >= HAL_PORT_COUNT`, `pinNumber >= 8U`) را با `false` رد می‌کنند.

</div>
