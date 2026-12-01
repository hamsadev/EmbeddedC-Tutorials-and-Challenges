<div dir="rtl">

# ماژول ۱۱: اشاره‌گر به تابع، الگوی `Callback` و `Polymorphism` در درایورنویسی (`DriverOps`)

## خب دوستان، وقتشه به کتابخونه‌هامون «رفتار» بدیم و درایورهای چندریختی بسازیم!

توی ماژول ۱۰ یاد گرفتیم چطور یک کتابخانه بسازیم که ویژگی‌ها (`Properties`) و متدهای خودش رو داشته باشه (`Semi-OOP`). اما دو تا مشکل بزرگ هنوز مونده:

1. **مشکل وابستگی و Polling در دکمه (`Key`):** توی مثال قبلی، `main` مجبور بود خودش وضعیت `Key` رو چک کنه و دستی `ledToggle()` رو صدا بزنه. اگه هم این کد رو ببریم داخل `key.c`، درایور دکمه برای همیشه گره می‌خوره به `led.h` و فردا که به‌جای LED یه Relay یا Buzzer داریم، مجبوریم `key.c` رو دستکاری کنیم!
2. **مشکل درایورهای تکراری برای سخت‌افزارهای هم‌نوع:** فرض کنید یه تابع `sendBanner()` می‌نویسید که قراره یه متن تشخیصی بفرسته. یه بار می‌خواید بفرستیدش روی **بافر RAM توی تست Host**، یه بار روی **UART**، یه بار روی **SPI**! بدون یک رابط مشترک، باید سه تا تابع `sendBannerToMem` و `sendBannerToUart` و `sendBannerToSpi` بنویسید.

توی این ماژول با **اشاره‌گر به تابع (`Function Pointer`)** هر دو مشکل رو خیلی شیک حل می‌کنیم و به سطح واقعی **Callback** و **Polymorphism در C** می‌رسیم!

---

## ۱. از `Property-Only` به `Callback` (دادن `Behavior` به کتابخانه)

اشاره‌گر به تابع به‌جای آدرس داده، آدرس یه **تابع** رو نگه می‌داره! با همین ترفند، درایور `Key` دیگه کاری نداره کی قراره واکنش نشون بده؛ فقط یه `KeyCallback` می‌پذیره و هر ماژولی می‌تونه رفتارش رو تحویل کلید بده ([key_callback.h](./examples/key_callback.h) و [key_callback.c](./examples/key_callback.c)):

<div dir="ltr">

```c
typedef void (*KeyCallback)(KeyEvent event, void *context);
```

</div>

<div dir="ltr">

```text
[ key_callback.c ] ---> if (cbEnabled && cb != NULL) cb(ev, ctx) ---> [ onKeyAction() ] ---> ledToggle()
```

</div>

سه تا نکته طلایی توی پیاده‌سازی Callbackها رو هیچ‌وقت یادتون نره:
- **چک قطعی `NULL`:** اگه هنوز Callback ثبت نشده (`cbKey->callback == NULL`)، هرگز صداش نزنید (روی AVR پرش به `0x0000` میکروکنترلر رو Reset می‌کنه و روی ARM Cortex-M باعث `HardFault` میشه!).
- **ارسال `void *context`:** تا Callback بدون متغیر گلوبال به شیء مورد نیازش (مثلاً `&statusLed`) دسترسی داشته باشه.
- **امکان خاموش/روشن کردن (`callbackKeySetEnabled`):** برای سناریوهایی مثل حالت شب که اعلان یک بخش باید موقتاً متوقف بشه.

---

## ۲. `Semi-OOP` و `Polymorphism` در C با جدول عملیات (`DriverOps / VTable`)

حالا بیایید همون حس‌وحال `OOP` (مثل Interface در C++ یا Java) رو توی C خالص بسازیم!
توی ماژول ۱۰ دیدیم `struct` می‌تونه **Properties** نگه داره. حالا اگه یک `struct` بسازیم که داخلش **فقط اشاره‌گر به توابع (`DriverOps` یا `VTable`)** باشه، و کنارش یه `void *ctx` بگذاریم، می‌تونیم یه رابط مشترک (`ByteStream`) بسازیم ([byte_stream.h](./examples/byte_stream.h) و [byte_stream.c](./examples/byte_stream.c)):

<div dir="ltr">

```text
  sendBanner(ByteStream *target, "hal-ok")  <-- یک تابع مشترک، کاملاً مستقل از سخت‌افزار!
                   |
          target->ops->writeByte(target->ctx, b)
             /                       \
            v                         v
  [ memStreamOps ]              [ upperStreamOps ]
  (MemStreamCtx in RAM)         (UpperStreamCtx / UART)
```

</div>

ببینید چه اتفاق قشنگی افتاد:
- تابع `sendBanner(ByteStream *target, ...)` اصلاً نمی‌دونه پشت `target` چی نشسته! یه بار بهش `memStreamBind(&s1, &memCtx)` می‌دیم و یه بار `upperStreamBind(&s2, &upperCtx)` — هر دو با همون یک تابع کار می‌کنن!
- اگر توی یکی از پیاده‌سازی‌ها یه قابلیت پشتیبانی نشه (مثلاً `upperStreamOps.readByte = NULL`)، توابع محافظت‌شده‌مون مثل `streamReadByte()` اول `NULL` بودن متد رو چک می‌کنن و خیلی امن `false` برمی‌گردونن.

> [!NOTE]
> **الگوی صنعتی در STM32 HAL و هسته لینوکس (`struct file_operations`):**
> این دقیقاً همون الگویی هست که در **`file_operations`** هسته لینوکس (`open`, `read`, `write`, `ioctl`)، سیستم‌عامل **Zephyr** (`device->api`) و ساختارهای درایور **STM32** استفاده میشه! یادگیری این الگو یعنی عملاً معماری درایورنویسی صنعتی C رو بلدید.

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

## اشتباهات رایج

> [!CAUTION]
> 1. **فراخوانی Function Pointer بدون بررسی `NULL`:** هم در Callbackها و هم داخل `DriverOps` (`stream->ops->readByte == NULL`) پیش از صدا زدن حتماً `!= NULL` را چک کنید.
> 2. **کست اشتباه `void *ctx`:** هنگام پیاده‌سازی درایور (مثل `memWrite(void *rawCtx, ...)`), ساختار دقیق `MemStreamCtx *` را با نوعی که هنگام `Bind` داده‌اید یکی نگه دارید و از `NULL` بودن آن مطمئن شوید.
> 3. **گذاشتن `delay` داخل Callback یا متد درایور:** رفتارهای ثبت‌شده در Callback باید سریع و غیرمسدودکننده باشند تا سوپرلوپ از کار نیفتد.

---

## تمرین‌ها

### الف) تمرین‌های جدول توابع و Function Pointer Array

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **ماشین‌حساب با جدول توابع:** تعریف `typedef bool (*MathOpFn)(int32_t a, int32_t b, int32_t *outResult);` برای چهار عمل اصلی. | کنترل تقسیم بر صفر (`b == 0`) و نامعتبر بودن کد عملیات. | ۳ |
| **۲** | **جدول دستورات سیستم (`runSystemCommand`):** اجرای عملیات مختلف سیستم بر اساس اندیس دستور از جدول Function Pointer. | کنترل `cmdIdx >= tableLen` و `NULL` بودن خانه جدول. | ۴ |
| **۳** | **خط لوله پردازش مرحله‌ای (`runPipeline`):** اجرای ترتیبی چند تابع پردازشی روی یک مقدار و توقف فوری در صورت شکست یکی از مراحل. | چک `NULL` برای آرایه توابع و هر خانه آن. | ۴ |
| **۴** | **سیاست افزایش حقوق کارمند (`Employee`):** نگهداری اشاره‌گر به تابع افزایش حقوق داخل ساختار `Employee` و اعمال آن روی باسابقه‌ترین کارمند. | ارسال آرایه با اشاره‌گر و بررسی `raisePolicy != NULL`. | ۵ |

### ب) تمرین‌های Callback و Polymorphism درایورها (`DriverOps`)

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۵** | **پیمایش آرایه با Callback (`forEachInt`):** اعمال یک تابع Callback روی تمام اعضای آرایه. | بررسی `arr == NULL` و `visitor == NULL`. | ۳ |
| **۶** | **کنترل دما در چند اتاق + حالت شب (`RoomController`):** تعریف اتاق نشیمن (آستانه `26°C`) و اتاق خواب (آستانه `24°C`) با قابلیت غیرفعال کردن Callback اتاق خواب در حالت شب (`setNightMode`). | بدون هیچ `delay` و با چک `callbackEnabled` و `!= NULL`. | ۴ |
| **۷** | **سنسور دوآستانه‌ای گلخانه (`DualThresholdSensor`):** دو Callback مجزا برای کمتر از کمینه (`onLow`) و بیشتر از بیشینه (`onHigh`). | تمام ساختارها ایستا و متعلق به فراخواننده. | ۵ |
| **۸** | **درایور نمایشگر چندریختی (`DisplayDevice` + `DisplayOps`):** تعریف رابط `DisplayOps` (`init`, `clear`, `printText`) و اتصال دو پیاده‌سازی متفاوت (مثلاً نمایشگر بافر متنی و نمایشگر حروف‌بزرگ) از طریق یک تابع واحد `renderStatusBanner(DisplayDevice *dev, ...)`. | بدون `malloc`؛ کنترل `dev == NULL`، `ops == NULL` و متدهای `NULL`. | ۶ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] هر فراخوانی Function Pointer یا متد داخل `Ops` پیش از اجرا با `!= NULL` چک می‌شود.
- [ ] تفاوت مراحل `Property-only (Semi-OOP)` ← `Callback (Behavior)` ← `VTable / DriverOps (Polymorphism)` را کاملاً می‌شناسم.
- [ ] می‌دانم در C به کمک `const Ops *ops` و `void *ctx` می‌توان بدون نیاز به C++ درایورهای چندریختی و قابل تست نوشت.

</div>
