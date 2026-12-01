<div dir="rtl">

# ماژول ۰۶: ماژولارسازی، کلاس‌های حافظه (`static`, `extern`) و کلمات کلیدی سخت‌افزار (`const`, `volatile`)

## خب دوستان، وقتی پروژه از یه فایل بزرگ‌تر میشه!

تا الان بیشتر کدهامون توی یک یا دو تا فایل جمع‌وجور جا می‌شدن. اما توی پروژه‌های واقعی مجبوریم کد رو تیکه‌تیکه کنیم و هر ماژول رو ببریم توی فایل `.h` و `.c` خودش، و از اون‌ور هم قراره کم‌کم بریم سراغ رجیسترهای واقعی میکروکنترلر. دقیقاً همین‌جا سه تا دردسر کلاسیک سر راهمون سبز میشن:

1. **خطای تکرار هدر و شکستن `if/else` با ماکرو:** اگه دو تا فایل یه هدر رو دوباره `#include` کنن، کامپایلر خطای `redefinition` میده؛ و اگه یه ماکروی دوخطی بنویسید:

<div dir="ltr">

```c
#define SET_PIN_BROKEN(reg, bit) reg |= (1U << bit); opsCount++

if (ready)
    SET_PIN_BROKEN(PORTB, 5);
else
    clearPin(); /* خطای کامپایل! else به هیچ if ای وصل نیست! */
```

</div>

2. **برخورد نام توی Linker (`multiple definition`):** اگه توی دو تا فایل `.c` مختلف هر دو متغیری به اسم `uint32_t internalCounter = 0;` تعریف کنید، هر فایل جداگانه کامپایل میشه، اما توی مرحله Link یهو خطای برخورد نام می‌گیرید!
3. **غیب شدن حلقه انتظار رجیستر زیر بهینه‌سازی `-Os`:** توی AVR معمولاً کد رو با `-Os` کامپایل می‌کنیم تا توی Flash جا بشه. حالا اگه بنویسید:

<div dir="ltr">

```c
void waitBroken(uint8_t *statusReg) {
    while ((*statusReg & 0x01U) == 0U) { }
}
```

</div>

کامپایلر کد رو نگاه می‌کنه و پیش خودش فکر می‌کنه «توی این حلقه که هیچ‌کس `*statusReg` رو عوض نمی‌کنه!»؛ پس فقط یه بار قبل از حلقه می‌خوندش و اگه صفر بود، تا ابد می‌چرخوندش توی یه حلقه بی‌نهایت — حتی اگه سخت‌افزار یه میکروثانیه بعد اون بیت رو `1` کرده باشه!

بیایید دقیقاً همون ابزارهایی که این سه تا مشکل رو حل می‌کنن یاد بگیریم.

---

## ۱. ابزارهای پیش‌پردازنده (`#ifndef`, `do-while(0)`, `_Static_assert`)

- **Header Guard (`#ifndef ... #define ... #endif`):** مثل یه نگهبان جلوی خونده شدن تکراری یه فایل `.h` رو توی یک فایل `.c` می‌گیره.
- **ماکروی ایمن `do { ... } while (0)`:** دستورات ماکرو رو می‌پیچه توی یک بلاک یکدست تا کنار `if/else` بدون آکولاد هم کاملاً درست کار کنه.
- **`_Static_assert` (C11):** اگه اندازه یه `struct` سخت‌افزاری تغییر کنه، قبل از اینکه حتی کد اجرا بشه، همون موقع کامپایل مچتون رو می‌گیره.

نمونه تمیز هر سه تاشون رو می‌تونید توی [bit_macros.h](./examples/bit_macros.h) ببینید.

---

## ۲. کلاس‌های حافظه (`static`, `extern` و یه اشاره کوتاه به `auto`/`register`)

این کلمه‌های کلیدی مشخص می‌کنن هر متغیر یا تابع تا کجا دیده بشه و تا کِی زنده بمونه:

| کلمه کلیدی | محل نوشتن | چه کار می‌کند؟ |
|---|---|---|
| **`static` (سطح فایل)** | متغیر یا تابع در فایل `.c` | فقط درون همان فایل `.c` دیده می‌شود؛ بهترین ابزار برای مخفی کردن جزئیات داخلی و جلوگیری از برخورد نام در Linker. |
| **`static` (داخل تابع)** | متغیر محلی | برخلاف متغیرهای عادی Stack، مقدارش بین فراخوانی‌های متوالی تابع حفظ می‌شود (`nextSequenceId`). |
| **`extern`** | فایل `.h` | به بقیه فایل‌ها خبر می‌دهد که این متغیر در یک فایل `.c` تعریف شده و فقط باید به همان اشاره کنند. |
| **`auto` و `register`** | تاریخی / منسوخ | `auto` پیش‌فرض متغیر محلی است؛ `register` در کامپایلرهای مدرن نادیده گرفته می‌شود و نمی‌توان `&` آن را گرفت. |

فایل‌های [counter_module.h](./examples/counter_module.h) و [counter_module.c](./examples/counter_module.c) نشون میدن چطور متغیرهای خصوصی ماژول رو پشت `static` قایم کنیم و متغیر مشترک رو با `extern` در اختیار بقیه بذاریم.

---

## ۳. `const`، `volatile` و ترکیب `const volatile`

- **`const`:** یعنی کد ما حق نداره این داده رو عوض کنه (و کامپایلر می‌تونه بفرستدش توی بخش فقط-خواندنی).
- **`volatile`:** یعنی به کامپایلر دستور میدیم **«هر بار خوندن و نوشتن این آدرس رو واقعاً توی حافظه انجام بده و هیچ‌وقت کش یا حذفش نکن!»** برای رجیسترهای سخت‌افزار و پرچم‌های مشترک با وقفه (`ISR`) حیاتی هست.
- **`const volatile`:** مخصوص رجیسترهای ورودی و وضعیت سخت‌افزار (مثل `PIND` یا `UCSR0A`)؛ یعنی سخت‌افزار می‌تونه مقدارش رو عوض کنه (`volatile`)، اما کد ما نباید روش بنویسه (`const`).

خروجی مثال [m06_modular_and_qualifiers.c](./examples/m06_modular_and_qualifiers.c) رو روی Host ببینید:

<!-- OUTPUT_START:m06_modular_and_qualifiers -->
<div dir="ltr">

```text
Module v1: simPortB=0x20, opsCount=1
const volatile status snapshot: 0x05
Module static counter=2, seq1=102, seq2=101
```

</div>
<!-- OUTPUT_END:m06_modular_and_qualifiers -->

خروجی شبیه‌سازی‌شده نسخه AVR ([avr/avr_main.c](./avr/avr_main.c)) روی `ATmega328P` (`simavr` / UART):

<!-- OUTPUT_START:avr_m06_qualifiers -->
<div dir="ltr">

```text
AVR Qualifiers v1: PORTB=0x20 ops=2 cnt=1
```

</div>
<!-- OUTPUT_END:avr_m06_qualifiers -->

#### مقایسه زنده اسمبلی `volatile` زیر `-Os` روی Godbolt

حتماً توی لینک پایین ببینید که کامپایلر برای `waitBroken` (که تبدیل میشه به یه حلقه بی‌نهایت!) و `waitCorrect` (که واقعاً رجیستر رو هر بار می‌خونه) چه کد اسمبلی‌ای تولید می‌کنه:
- [مقایسه زنده `volatile` در Godbolt (x86-64 vs AVR `-Os`)](https://godbolt.org/clientstate/eyJzZXNzaW9ucyI6W3siaWQiOjEsImxhbmd1YWdlIjoiYyIsInNvdXJjZSI6IiNpbmNsdWRlIDxzdGRpbnQuaD5cblxuLyogV2l0aG91dCB2b2xhdGlsZTogdW5kZXIgLU9zLCBjb21waWxlciBjYWNoZXMgKnJlZyBvbmNlIGFuZCBsb29wcyBmb3JldmVyISAqL1xudm9pZCB3YWl0QnJva2VuKHVpbnQ4X3QgKnN0YXR1c1JlZykge1xuICAgIHdoaWxlICgoKnN0YXR1c1JlZyAmIDB4MDFVKSA9PSAwVSkge1xuICAgIH1cbn1cblxuLyogV2l0aCB2b2xhdGlsZTogdW5kZXIgLU9zLCBjb21waWxlciByZS1yZWFkcyAqc3RhdHVzUmVnIG9uIGV2ZXJ5IGl0ZXJhdGlvbiAqL1xudm9pZCB3YWl0Q29ycmVjdChjb25zdCB2b2xhdGlsZSB1aW50OF90ICpzdGF0dXNSZWcpIHtcbiAgICB3aGlsZSAoKCpzdGF0dXNSZWcgJiAweDAxVSkgPT0gMFUpIHtcbiAgICB9XG59XG4iLCJjb21waWxlcnMiOlt7ImlkIjoiY2cxNDIiLCJvcHRpb25zIjoiLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifSx7ImlkIjoiY2F2cmcxNDIwIiwib3B0aW9ucyI6Ii1tbWN1PWF0bWVnYTMyOHAgLXN0ZD1jMTEgLU9zIC1XYWxsIC1XZXh0cmEifV19XX0)

---

## اشتباهات رایج

> [!CAUTION]
> 1. **تعریف متغیر داخل فایل `.h`:** نوشتن `uint8_t myVar = 0;` در هدر باعث خطای `multiple definition` در Linker می‌شود.
> 2. **ارزیابی دوگانه در ماکرو:** ماکرویی مثل `#define SQUARE(x) ((x) * (x))` اگر با `SQUARE(i++)` صدا زده شود، `i` را دوبار زیاد می‌کند! هرجا تایپ مشخص است تابع `static inline` بنویسید.
> 3. **جایگاه اشتباه `volatile` در پوینتر:** `volatile uint8_t *p` یعنی «محتوای رجیستر تغییر می‌کند» (درست)؛ اما `uint8_t * volatile p` یعنی «خود آدرس پوینتر متغیر است» (معمولاً غلط).
> 4. **فراموش کردن `volatile` روی فلگ‌های ISR:** هر متغیری که هم در `main` و هم در وقفه تغییر می‌کند باید `volatile` باشد.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **تکمیل `bit_macros.h`:** اضافه کردن ماکروهای `REG_TOGGLE_BIT(reg, bit)` و `REG_READ_BIT(reg, bit)` با `do-while(0)` و پرانتزگذاری کامل. | تست در `if/else` بدون آکولاد و بدون هشدار `-Wconversion`. | ۲ |
| **۲** | **ماژول کپسوله‌شده Ring Buffer (`ring_buf.h` / `.c`):** پیاده‌سازی بافر حلقوی ۱۶ بایتی با آرایه و اندیس‌های `static` (مخفی از بیرون) و توابع `ringPush`, `ringPop`, `ringCount`. | تست پر شدن کامل بافر و خالی بودن بافر. | ۴ |
| **۳** | **انتظار با Timeout (`waitBitWithTimeout`):** تابعی که بدون گیر افتادن ابدی، نهایتاً تا `maxSpins` بار یک بیت از `const volatile uint8_t *reg` را بررسی کند. | تست روی شبیه‌ساز بایت در حافظه. | ۴ |
| **۴** | **الگوی Singleton برای تنظیمات سیستم بدون `malloc` (`system_config.h` / `.c`):** نگهداری یک نمونه `static SystemConfig` داخل `.c` و برگرداندن آدرس آن از `getSystemConfig(void)`. | بدون `malloc`/`free`؛ مقداردهی پیش‌فرض یک‌باره. | ۵ |
| **۵** | **اعتبارسنجی چیدمان فریم با `_Static_assert`:** تعریف `UartFrameHeader` و تضمین سایز دقیق ۴ بایتی در زمان کامپایل. | خطای فوری کامپایلر در صورت تغییر ترتیب یا سایز فیلدها. | ۳ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] تمام `.h`ها Header Guard دارند و هیچ متغیری داخل `.h` تعریف نشده است.
- [ ] متغیرها و توابع داخلی هر ماژول با `static` محافظت شده‌اند.
- [ ] همه پوینترهای متصل به رجیستر یا فلگ وقفه `volatile` هستند.
- [ ] ماکروهای چنددستوری با `do { ... } while (0)` بسته شده‌اند.

</div>
