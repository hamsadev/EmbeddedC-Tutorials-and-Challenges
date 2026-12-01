<div dir="rtl">

# ماژول ۱۰: مهندسی کتابخانه به سبک `Semi-OOP` (`App-First`)، الگوی ۲بیتی کلید و ۳ مدل مالکیت حافظه

## خب دوستان، چطور یه کتابخانه تمیز رو از صفر طراحی کنیم؟

توی ماژول ۰۹ لایه `HAL` رو ساختیم تا بتونیم بدون درگیر شدن با رجیسترها، پایه بخونیم و بنویسیم. حالا سوال اصلی اینه: وقتی توی یه پروژه واقعی می‌خوایم مثلاً کتابخانه دکمه (`Key`) یا چراغ (`LED`) بنویسیم، **از کجا شروع کنیم؟**

خیلی‌ها میرن مستقیم سراغ نوشتن کدهای تو در تو توی `.c` و بعد وسط راه گیر می‌کنن! روش استاندارد و صنعتی که به **طراحی از دید مصرف‌کننده (`App-First → .h → .c`)** معروفه، دقیقاً این ۵ قدمه:

1. **دو فایل هم‌نام بسازید:** مثلاً `key.h` و `key.c` (اسم دقیقاً معادل چیزی که قراره راه بندازید) و بالای `.h` حتماً **Header Guard** (`#ifndef KEY_H`) بگذارید.
2. **یه `struct` به اسم ماهیت شیء بسازید (`Properties`):** توی `.h` بنویسید `typedef struct { ... } Key;` و از خودتون بپرسید «یه دکمه Push Button چه ویژگی‌هایی داره که توی کد نیازشون دارم؟» (به کدوم درگاه و پین وصل شده؟ Pull-Up هست یا Pull-Down؟ وضعیت فعلیش چیه؟).
3. **قبل از نوشتنِ `.c`، برید توی `app` (`main`) فرض کنید کتابخانه آماده‌ست!** مثلاً بنویسید:
   ```c
   Key key;
   keyInit(&key, btnPin, true, 30U, 300U);
   KeyEvent ev = keyProcess(&key, 10U);
   ```
   دقیقاً همین‌جا خودبه‌خود معلوم میشه ساختار `Key` چه فیلدهایی می‌خواد و پروتوتایپ توابع `.h` چطوری باید باشه! به این ترکیبِ `struct` (ویژگی‌ها/Properties) + توابعی که `Key *self` می‌گیرن (متدها/Methods) میگیم **`Semi-OOP`**!
4. **پیاده‌سازی منطق در `.c`:** حالا فایل `.h` تکمیل شده؛ میریم سراغ `.c` و منطق داخلی رو پیاده می‌کنیم (و اگه حین پیاده‌سازی فیلد کمکی مثل `timerMs` لازم شد، به `struct` اضافه می‌کنیم).

---

## ۱. الگوی طلایی ۲بیتی برای خواندن کلید (`Shift-Sample` در برابر ماشین حالت کامل)

یه روش فوق‌العاده تمیز و کاربردی برای خواندن کلید (که دقیقاً از مهارت بیتی ماژول ۰۵ و تایمر `1 ms` ماژول ۰۸ استفاده می‌کنه) اینه که با نرخ منظم (مثلاً هر ۱۰ یا ۲۰ میلی‌ثانیه) پایه رو بخونیم و بریزیم توی ۲ بیتِ کم‌ارزش یک بایت:

<div dir="ltr">

```c
keyState = (uint8_t)(((unsigned int)keyState << 1U) | pressedBit) & 0x03U;
```

</div>

ببینید این ۲ بیت چطور بدون هیچ متغیر اضافه‌ای **هم دیبانس** و **هم هر ۴ حالت سطح و لبه** رو بهمون میده!

<div dir="ltr">

```text
Previous bit | Current bit | keyState (2 bits) | Meaning
-------------+-------------+-------------------+--------------------------------
     0       |      0      | 0b00 (0)          | KEY_BIT_RELEASED  (رهاشده پایدار)
     0       |      1      | 0b01 (1)          | KEY_BIT_PRESSING  (لبه فشرده‌شدن!)
     1       |      1      | 0b11 (3)          | KEY_BIT_PRESSED   (فشرده پایدار)
     1       |      0      | 0b10 (2)          | KEY_BIT_RELEASING (لبه رهاشدن!)
```

</div>

و هر وقت به قابلیت‌های پیشرفته‌تر مثل زمان متفاوت دیبانس یا **Long Press** نیاز داشتیم، همین `Key` رو تبدیل می‌کنیم به ماشین حالت ۵ وضعیتیِ تایمرمحور در [key.h](./examples/key.h) و [key.c](./examples/key.c) کنار کتابخانه [led.h](./examples/led.h) و [led.c](./examples/led.c).

---

## ۲. سه مدل مالکیت حافظه در کتابخانه‌ها (چرا `static` و `static const` اینجا حیاتی میشن!)

روال طراحی `App-First` در همه کتابخانه‌ها مشترکه، اما یک تصمیم مهم همیشه پیش رومونه: **حافظه ساختارها بیرون از کتابخانه زندگی کنه یا داخل `.c`؟**

| مدل معماری | حافظه کجاست؟ | چه زمانی بهترین انتخابه؟ | مثال در دوره |
|---|---|---|---|
| **۱. Single-Instance** | یک `static Struct` مخفی داخل `.c` | سخت‌افزاری که توی برد فقط یک دونه ازش داریم (مثل تنظیمات سیستم یا LCD اصلی) | `system_config.c` (ماژول ۰۷) |
| **۲. External Multi-Instance** | کاربر بیرون می‌سازه (`Led a, b;`) و `&a` رو میده به تابع | کتابخانه‌های منعطف بدون محدودیت تعداد ثابت در `.c` و صفر `malloc` | [led.h](./examples/led.h) و [key.h](./examples/key.h) |
| **۳. Internal-Pool Multi-Instance (`Add + Index`)** | آرایه `static Key keyPool[MAX]` داخل `.c` + جداول `static const` | وقتی می‌خوایم حافظه کاملاً کپسوله و مخفی بمونه و کاربر فقط با **Index/Handle** کلیدها رو بخونه | [key_pool.h](./examples/key_pool.h) و [key_pool.c](./examples/key_pool.c) |

دقت کنید توی مدل سوم ([key_pool.c](./examples/key_pool.c)):
- آرایه `static PooledKey keyPool[KEY_POOL_CAPACITY]` با `static` کاملاً از بیرون مخفی شده (کپسوله‌سازی واقعی).
- جدول تبدیل `static const HalPinDir pullModeToHalDir[2]` با `static const` ثابت و فقط‌خواندنی نگه داشته شده (روی **STM32** خودکار توی Flash می‌شینه، و روی **AVR** با `PROGMEM` در Flash می‌مونه).
- کاربر به جای تعریف مستقیم `struct` فقط صدا می‌زنه: `keyPoolAdd(pin, KEY_PULL_UP, &idx);` و از اون به بعد با `idx` کار می‌کنه!

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (`GPIO_InitTypeDef`):**
> دقیقاً همین الگوی طراحی در کتابخانه‌های **STM32 HAL** هم دیده میشه: اول یک ساختار توصیف ویژگی (`GPIO_InitTypeDef cfg = {.Pin = GPIO_PIN_0, .Mode = GPIO_MODE_INPUT, .Pull = GPIO_PULLUP};`) پر می‌شه و به تابع `Init` داده میشه؛ و در سطح درایورهای کپسوله‌شده هم دقیقاً از همین جداول `static const` برای نگاشت پین/پورت و حافظه استاتیک داخلی یا `Opaque Handle` استفاده میشه!

خروجی واقعی دموی هر دو روش External Multi-Instance و Internal-Pool + 2-bit Shift Key ([m10_library_design_demo.c](./examples/m10_library_design_demo.c)):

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

## شبیه‌سازی زنده AVR با پروژه‌های **Wokwi** (مبتنی بر تایمر `1 ms` بدون `_delay_ms`)

نسخه AVR کتابخانه‌های `LED` و `Key` (مبتنی بر `Timer0` 1 ms بدون هیچ `_delay_ms`) برای اجرا در Arduino Uno روی VS Code و [Wokwi](https://wokwi.com/) آماده‌اند:

- **پروژه LED:** [avr_led_main.c](./avr/avr_led_main.c) | [wokwi.toml](./avr/wokwi_led/wokwi.toml) | [diagram.json](./avr/wokwi_led/diagram.json)
- **پروژه Key + LED:** [avr_key_main.c](./avr/avr_key_main.c) | [wokwi.toml](./avr/wokwi_key/wokwi.toml) | [diagram.json](./avr/wokwi_key/diagram.json)

توی این ماژول دیدیم چطور به `struct` ویژگی (`Property`) و متد بدیم؛ اما هنوز `app` مجبوره خودش هی بپرسه «کلید فشرده شد یا نه؟». توی ماژول ۱۱ با **الگوی `Callback` و `Polymorphism`** یاد می‌گیریم چطور به کتابخانه **رفتار (`Behavior`)** هم بدیم!

---

## اشتباهات رایج

> [!CAUTION]
> 1. **استفاده از `malloc` در `keyPoolAdd` یا `ledInit`:** در میکروکنترلرها از آرایه ثابت `static` (حافظه داخلی) یا ساختار متعلق به فراخواننده استفاده کنید.
> 2. **نداشتن چک `initialized` و `NULL`:** متدهایی که `Led *self` یا `Key *self` می‌گیرند باید قبل از دست زدن به فیلدها `NULL` و `initialized` را بررسی کنند.
> 3. **خارج شدن `keyIndex` از محدوده `activeKeyCount`:** در مدل `Internal-Pool` همیشه قبل از اندیس‌دهی به `keyPool[idx]` شرط `idx >= activeKeyCount` چک شود.
> 4. **قرار دادن `delay` درون تابع نمونه/پروسس کتابخانه:** منطق کتابخانه باید صرفاً با تیک تایمر (`elapsedMs` یا فراخوانی دوره‌ای) جلو برود.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **چشمک‌زن غیرمسدودکننده برای `LED` (`ledBlinkProcess`):** تغییر وضعیت LED بر اساس `elapsedMs` و دوره `halfPeriodMs` بدون هیچ `delay`. | پشتیبانی از چند LED با سرعت‌های متفاوت و صفر شدن تایمر در `ledOff()`. | ۴ |
| **۲** | **تشخیص دوبار کلیک (`KEY_EVENT_DOUBLE_CLICK`):** گسترش ماشین حالت `Key` با بازه `doubleClickWindowMs`. | بدون تاخیر مسدودکننده و بدون تداخل با تک‌کلیک عادی. | ۵ |
| **۳** | **ساختار کنترل موتور (`Motor` با سبک `App-First`):** تعریف `Motor` (مدل External Multi-Instance) با پین‌های فعال‌سازی/جهت و توابع `motorInit`, `motorSetSpeed`, `motorSetDirection`. | تمام نمونه‌ها متعلق به فراخواننده باشند و `self != NULL` چک شود. | ۴ |
| **۴** | **اسکن هم‌زمان استخر کلیدها (`keyPoolSampleAll`) با الگوی ۲بیتی:** گسترش کتابخانه Internal-Pool برای افزودن کلید (`keyPoolAdd`)، نمونه‌برداری تمام کلیدها با `((s << 1) \| bit) & 0x03` و برگرداندن تعداد کلیدهای در لبه فشرده‌شدن (`KEY_BIT_PRESSING`). | استفاده از آرایه `static` داخلی، جدول `static const` برای `Pull` و کنترل سرریز ظرفیت. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] می‌توانم برای هر سخت‌افزار جدید اول در `app` کاربری‌اش را بنویسم و سپس `.h` (Properties + Methods) و `.c` را استخراج کنم.
- [ ] الگوی ۲بیتی `((keyState << 1) | rawBit) & 0x03` و معنای هر ۴ حالت (`00`, `01`, `11`, `10`) را کامل درک کرده‌ام.
- [ ] تفاوت ۳ مدل مالکیت حافظه (`Single-Instance`، `External Multi-Instance` و `Internal-Pool Add+Index` با `static` و `static const`) را می‌دانم.

</div>
