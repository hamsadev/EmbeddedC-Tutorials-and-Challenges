<div dir="rtl">

# آموزش و تمرین‌های Embedded C پیشرفته (`Windows → AVR`)

خب دوستان، خوش اومدید به دوره عملی و پروژه‌محور **زبان C در سیستم‌های نهفته (`Embedded C`)**! توی این مسیر قدم‌به‌قدم از مفاهیم پایه حافظه و اشاره‌گر روی **ویندوز** شروع می‌کنیم، با ساختارهای داده و پروتکل‌های باینری جلو میریم، و در نهایت به جایی می‌رسیم که یه معماری تمیز و صنعتی شامل **لایه انتزاع سخت‌افزار (`HAL`)**، درایورهای غیرمسدودکننده و سیستم رویدادمحور رو روی میکروکنترلر **AVR (`ATmega328P`)** اجرا می‌کنیم.

> قبل از شروع کدزدن، حتماً یه نگاه به [راهنمای سبک و استانداردهای کدنویسی (`STYLE_GUIDE.md`)](./STYLE_GUIDE.md) بندازید تا از اول کدهامون یکدست و تمیز باشه.

---

## نقشه مسیر دوره (۸ ماژول از ویندوز تا AVR)

| فصل | عنوان و لینک درس | موضوعات و دستاوردهای عملی |
|---|---|---|
| **۰۱** | [استاندارد کد خوب و قابلیت حمل](./modules/01-code-quality/README.md) | ۸ ویژگی کد مهندسی، `<stdint.h>`، `<stdbool.h>`، جلوگیری از سرریز بین ویندوز و AVR، فلگ‌های سخت‌گیرانه کامپایلر |
| **۰۲** | [نقشه حافظه و اشاره‌گرهای پایه](./modules/02-memory-and-pointers/README.md) | ۶ مولفه متغیر (`Compile-Time` vs `Run-Time`)، بخش‌های حافظه (`.text`, `.rodata`, `.data`, `.bss`, Stack/Heap)، معماری هاروارد، باس سیستم، اشاره‌گرها، آرایه‌ها و رشته‌ها با `const` |
| **۰۳** | [اشاره‌گرهای پیشرفته](./modules/03-advanced-pointers/README.md) | اشاره‌گر عمومی `void *`، اشاره‌گر به اشاره‌گر (`**`)، مدیریت امن `realloc`، قوانین Alignment و Strict Aliasing |
| **۰۴** | [داده‌های ساخت‌یافته و Alignment](./modules/04-structured-data/README.md) | `struct` و `typedef`، کد خطا با `enum`، پروژه دیتابیس دانشجو، بهینه‌سازی Padding/Alignment و `#pragma pack` |
| **۰۵** | [سریالسازی و دیسریالسازی داده](./modules/05-serialization/README.md) | بسته‌بندی باینری Byte-Shift در برابر Overlay، Endianness و انتقال داده یکسان بین ویندوز و AVR |
| **۰۶** | [ماژولارسازی، کلاس‌های حافظه و `volatile`](./modules/06-modular-c-and-qualifiers/README.md) | Header Guard، ماکروهای `do-while(0)`، `_Static_assert`، `static`/`extern`، `const` و `volatile` برای رجیسترهای سخت‌افزار |
| **۰۷** | [انتزاع سخت‌افزار (`HAL`) و درایورهای `LED`/`Key`](./modules/07-hal-and-drivers/README.md) | طراحی `hal_gpio` دوهدفه (ویندوز + AVR)، نگاشت `GpioPort *`، درایور `LED` و ماشین حالت غیرمسدودکننده `Key` |
| **۰۸** | [اشاره‌گر به تابع، رویدادها و لاگر پورتابل](./modules/08-function-pointers-and-events/README.md) | Callback در درایور `Key`، مدیریت رویداد با `union` + جدول توابع، و لاگر `<stdarg.h>` با `__FILE__`/`__LINE__` |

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
