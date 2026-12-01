<div dir="rtl">

# آموزش و تمرین‌های Embedded C پیشرفته (`Host → AVR / ARM STM32`)

یه تیکه کد C که روی لپ‌تاپ خودتون تر و تمیز و بدون حتی یه اخطار اجرا میشه، چرا ممکنه روی یه میکروکنترلر ۸ بیتی سرریز بده، روی ARM Cortex-M یهو بره توی `HardFault` یا با روشن کردن بهینه‌ساز `-Os` کلاً غیبش بزنه؟

این دوره عملی و پروژه‌محور دقیقاً برای جواب دادن به همین سوال‌ها ساخته شده. توی ۱۲ ماژول پیوسته، قدم‌به‌قدم از مبانی حافظه و پوینتر روی **کامپیوتر (Host)** شروع می‌کنیم، لایه‌لایه می‌ریم سراغ ساختارهای داده، دستکاری بیت‌ها و رجیسترها و پروتکل‌های باینری، و آخر سر می‌رسیم به طراحی یه Firmware واقعی و استاندارد بدون سیستم‌عامل شامل **وقفه‌ها و اتمیسیتی**، **لایه انتزاع سخت‌افزار (`HAL`)**، کتابخونه‌های **Semi-OOP**، **درایورهای چندریختی (`Polymorphic Drivers`)**، گذرگاه رویداد و **`Watchdog`** روی **AVR (`ATmega328P`)** — همراه با مقایسه و نگاشت دقیق به معماری ۳۲ بیتی **ARM Cortex-M / STM32**.

> قبل از شروع کدزدن، حتماً یه نگاه به [راهنمای سبک و استانداردهای کدنویسی (`STYLE_GUIDE.md`)](./STYLE_GUIDE.md) بندازید تا از همون اول کدهامون یکدست و حرفه‌ای باشه.

---

## نقشه مسیر دوره (۱۲ ماژول از Host تا Firmware واقعی)

| فصل | عنوان و لینک درس | موضوعات و دستاوردهای عملی |
|---|---|---|
| **۰۱** | [استاندارد کد خوب و قابلیت حمل](./modules/01-code-quality/README.md) | ۸ ویژگی کد مهندسی، `<stdint.h>`، `<stdbool.h>`، مقایسه عرض `int` بین PC، AVR و STM32 |
| **۰۲** | [نقشه حافظه و اشاره‌گرهای پایه](./modules/02-memory-and-pointers/README.md) | ۶ مولفه متغیر (`Compile-Time` vs `Run-Time`)، بخش‌های حافظه، هاروارد AVR در برابر فضای ۴GB در ARM/STM32، اشاره‌گرها و رشته‌ها |
| **۰۳** | [اشاره‌گرهای پیشرفته](./modules/03-advanced-pointers/README.md) | اشاره‌گر عمومی `void *`، اشاره‌گر به اشاره‌گر (`**`)، مدیریت امن `realloc`، قوانین Alignment و Strict Aliasing |
| **۰۴** | [داده‌های ساخت‌یافته و Alignment](./modules/04-structured-data/README.md) | `struct` و `typedef`، کد خطا با `enum`، پروژه دیتابیس دانشجو، Padding/Alignment و `HardFault` در ARM Cortex-M |
| **۰۵** | [عملیات بیتی، رجیسترها و تله `Bit-Fields`](./modules/05-bitwise-and-registers/README.md) | ماسک و شیفت بیتی ایمن، Promotion در AVR ۱۶بیتی، ممنوعیت `Bit-fields` در I/O و رجیستر اتمیک `GPIOx->BSRR` در STM32 |
| **۰۶** | [سریالسازی و دیسریالسازی داده](./modules/06-serialization/README.md) | بسته‌بندی باینری Byte-Shift در برابر Overlay، Endianness و انتقال داده یکسان بین PC، AVR و STM32 |
| **۰۷** | [ماژولارسازی، `static inline`، `volatile` و `PROGMEM`](./modules/07-modular-c-and-qualifiers/README.md) | Header Guard، `do-while(0)`، `static inline` vs ماکرو، ماتریس ۴تایی `const`/`volatile` و `PROGMEM` در AVR مقابل Flash در STM32 |
| **۰۸** | [وقفه‌ها، اتمیسیتی، صف `ISR` و تایمر `1 ms`](./modules/08-interrupts-atomicity-and-timing/README.md) | جلوگیری از `Torn Read` با Critical Section (`SREG` vs `PRIMASK`/`__DMB()`)، صف حلقوی `ISR ↔ Main` و تایمر `1 ms` (`Timer0` vs `SysTick`) |
| **۰۹** | [انتزاع سخت‌افزار (`HAL`) و کنترل `GPIO`](./modules/09-hal-and-drivers/README.md) | طراحی `hal_gpio` چندهدفه (`win`/`avr`)، نگاشت `GpioPort *` و مقایسه با `GPIO_TypeDef` / `BSRR` در STM32 |
| **۱۰** | [طراحی کتابخانه `Semi-OOP` و الگوی ۲بیتی کلید](./modules/10-semi-oop-and-library-design/README.md) | متدولوژی `App-First → .h → .c`، الگوی ۲بیتی `00/01/11/10`، `LED`/`Key` با `1 ms Tick` و ۳ مدل حافظه (`Single` / `External` / `Internal Pool`) |
| **۱۱** | [اشاره‌گر به تابع، `Callback` و `Polymorphism` درایورها](./modules/11-callbacks-and-polymorphic-drivers/README.md) | تبدیل Polling به `KeyCallback` و درایورهای چندریختی با `DriverOps` / `VTable` (`ByteStream`) |
| **۱۲** | [رویدادها، لاگر پورتابل و معماری نهایی Firmware](./modules/12-events-logger-and-architecture/README.md) | Tagged `union` + جدول توابع، لاگر `<stdarg.h>` و معماری `Superloop` + `Watchdog` (`wdt`/`IWDG`) + `EMBEDDED_ASSERT` |

---

## اجرا، تست و شبیه‌سازی کدها

تمام مثال‌ها و تست‌های این مخزن فایل‌های واقعی C11 هستن و دقیقاً کنار متن هر درس نگهداری میشن.

### ۱. اجرا روی سیستم خودتون (ویندوز / لینوکس)

با داشتن `gcc`، `cmake`، `ninja` (یا `mingw32-make`) و `python3` می‌تونید کل مثال‌ها و تست‌ها رو با یه دستور کامپایل و اجرا کنید:

<div dir="ltr">

```bash
python scripts/build_and_sync.py
```

</div>

اگه خواستید خروجی اجرای مثال‌ها هم خودکار توی متن فایل‌های `README.md` آپدیت بشه:

<div dir="ltr">

```bash
python scripts/build_and_sync.py --sync
```

</div>

### ۲. شبیه‌سازی AVR و اجرا توی مرورگر

- **Wokwi Simulator:** برای ماژول‌های سخت‌افزاری (`GPIO`, `LED`, `Key`, `Logger`) فایل‌های `diagram.json` و `wokwi.toml` آماده شده است.
- **Godbolt Compiler Explorer:** در درس‌های Alignment و `volatile` لینک مستقیم مقایسه کد اسمبلی `x86-64` و `AVR` قرار دارد.
- **GitHub Codespaces:** با فایل `.devcontainer/devcontainer.json` محیط کامل `gcc`، `avr-gcc` و `simavr` به‌صورت آماده بالا می‌آید.

---

## دسترسی به پاسخ تمرین‌ها

برای دسترسی به مخزن خصوصی پاسخ‌ها ([`EmbeddedC-Solutions`](https://github.com/hamsadev/EmbeddedC-Solutions)) کافیه همین مخزن رو **Star** کنید تا دسترسی به‌صورت خودکار براتون فعال بشه.

---

## مجوز انتشار (License)

این پروژه تحت لایسنس [Creative Commons Attribution 4.0 International (CC BY 4.0)](./LICENSE.md) منتشر شده است.

</div>
