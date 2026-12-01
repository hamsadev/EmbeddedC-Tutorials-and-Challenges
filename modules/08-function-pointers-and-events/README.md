<div dir="rtl">

# ماژول ۰۸: اشاره‌گر به تابع، Callback، معماری رویدادمحور (`union` + آرایه توابع) و لاگر پورتابل

## خب دوستان، وقتی ماژول‌ها نباید همدیگر رو بشناسن!

توی مثال ماژول ۰۷ دیدیم که `main` مجبور بود خودش وضعیت دکمه رو چک کنه و دستی `ledToggle()` رو صدا بزنه. اگه هم این کد رو ببریم داخل `key.c`، درایور دکمه برای همیشه گره می‌خوره به `led.h` و فردا که به‌جای LED یه Relay یا Buzzer داشته باشیم، مجبوریم بریم توی `key.c` دست ببریم!

کنار این، توی یه سیستم نهفته واقعی دو تا نیاز مهم دیگه هم داریم:
1. رویدادهای جورواجور (کلید، تایمر، هشدار سنسور) هر کدوم داده‌های خودشون رو دارن و یه `switch-case` غول‌پیکر خیلی زود کد رو غیرقابل‌خواندن می‌کنه.
2. برای دیباگ یه تابع مثل `printf` می‌خوایم که هر تعداد آرگومان گرفت چاپ کنه، روی ویندوز بره توی کنسول و روی AVR بره روی UART، اسم فایل و خط رو هم بزنه، و توی نسخه نهایی با یه سوئیچ صفر بشه و هیچی فضا نگیره!

---

## ۱. اشاره‌گر به تابع (`Function Pointer`) و `Callback` توی درایور `Key`

اشاره‌گر به تابع به‌جای آدرس داده، آدرس یه **تابع** رو نگه می‌داره! با همین ترفند، درایور `Key` دیگه کاری نداره کی قراره واکنش نشون بده؛ فقط یه `KeyCallback` می‌پذیره و هر ماژولی می‌تونه تابع خودش رو بهش وصل کنه:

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

توی فایل‌های [key_callback.h](./examples/key_callback.h) و [key_callback.c](./examples/key_callback.c) سه تا نکته طلایی رو رعایت کردیم:
- **چک قطعی `NULL`:** اگه هنوز Callback ثبت نشده (`cbKey->callback == NULL`)، هیچ‌وقت صداش نمی‌زنیم (روی AVR پرش به آدرس صفر میکروکنترلر رو Reset می‌کنه!).
- **پاس دادن `void *context`:** تا Callback بدون نیاز به متغیر گلوبال به شیء مورد نیازش (مثلاً `&statusLed`) برسه.
- **کلید خاموش/روشن (`callbackKeySetEnabled`):** برای وقت‌هایی مثل حالت شب که می‌خوایم بعضی اعلان‌ها موقتاً ساکت بشن.

---

## ۲. مدیریت رویداد با Tagged `union` + جدول `Function Pointer`ها

برای اینکه رویدادهای مختلف الکی RAM مصرف نکنن، داده‌هاشون رو می‌ریزیم توی یک `union` و با یه `enum EventType` مشخص می‌کنیم دقیقاً کدوم عضو الان معتبره:

<div dir="ltr">

```c
typedef struct {
    EventType type;   /* مشخص می‌کند کدام عضو union معتبر است */
    EventData data;   /* حافظه مشترک بین رویداد کلید، تایمر و سنسور */
} SystemEvent;

typedef void (*EventHandler)(const SystemEvent *event, void *context);
```

</div>

حالا به‌جای یه `switch-case` طولانی، یه آرایه از اشاره‌گر به توابع (`EventHandler handlers[EVENT_COUNT]`) می‌سازیم؛ هر بار رویدادی میاد، بازه `type` و `!= NULL` بودن خانه جدول رو چک می‌کنیم و مستقیم تابع مربوطه رو اجرا می‌کنیم ([event_bus.h](./examples/event_bus.h) / [event_bus.c](./examples/event_bus.c)).

### مقایسه با الگوی `CallbackUnion`
توی فایل [event_bus.h](./examples/event_bus.h) الگوی `CallbackUnion` رو هم می‌بینید که یه `struct` از Callbackهای اسم‌دار (`onStart`, `onTick`, `onStop`) رو کنار آرایه `list[3]` توی یک `union` می‌ذاره. اینطوری هم می‌تونید با اسم خاص صداش بزنید و هم با حلقه `for` کل آرایه رو بگردید؛ فقط یادتون باشه همه اعضا باید دقیقاً از **یک نوع Function Pointer** باشن و توی حلقه حتماً `!= NULL` چک بشه.

---

## ۳. لاگر پورتابل با `<stdarg.h>` و `__FILE__` / `__LINE__`

برای ساخت تابع لاگ با تعداد آرگومان نامحدود، میایم سراغ `<stdarg.h>` (`va_list`, `va_start`, `vsnprintf`, `va_end`) و خروجی رو از طریق یه Function Pointer (`LogOutputFn`) روی ویندوز می‌فرستیم به `stdout` و روی AVR می‌فرستیم روی **UART** ([logger.h](./examples/logger.h) / [logger.c](./examples/logger.c)):

- وقتی `LOG_ENABLED == 1` باشه: ماکروهای `LOG_INFO(...)` و `LOG_ERROR(...)` خودکار اسم فایل (`__FILE__`) و شماره خط (`__LINE__`) رو می‌چسبونن به پیام.
- وقتی `LOG_ENABLED == 0` باشه: هر دو ماکرو تبدیل میشن به `((void)0)` تا توی نسخه نهایی AVR **صفر بایت Flash و RAM** مصرف کنن و حتی عبارت‌های داخلشون هم اجرا نشن!

خروجی کامل دمو روی Host ([m08_events_and_logger_demo.c](./examples/m08_events_and_logger_demo.c)):

<!-- OUTPUT_START:m08_events_and_logger_demo -->
<div dir="ltr">

```text
[INF] m08_events_and_logger_demo.c:14 | Callback toggled LED -> ON
[INF] m08_events_and_logger_demo.c:21 | Dispatcher: keyId=1 pressed=YES
[ERR] m08_events_and_logger_demo.c:27 | Dispatcher: sensor=2 over-temp=85 C
CallbackUnion slot 0 executed
CallbackUnion slot 1 executed
```

</div>
<!-- OUTPUT_END:m08_events_and_logger_demo -->

### شبیه‌سازی زنده لاگر UART روی AVR در Wokwi
نسخه AVR همین لاگر و جدول رویدادها توی [avr_logger_main.c](./avr/avr_logger_main.c) با تنظیمات [wokwi.toml](./avr/wokwi_logger/wokwi.toml) و [diagram.json](./avr/wokwi_logger/diagram.json) آماده‌ست.

خروجی شبیه‌سازی‌شده روی UART میکروکنترلر `ATmega328P` (`simavr`):

<!-- OUTPUT_START:avr_m08_logger -->
<div dir="ltr">

```text
[INF] avr_logger_main.c:48 | AVR UART Logger ready
[ERR] avr_logger_main.c:41 | AVR Alert: sensor=1 temp=82 C
```

</div>
<!-- OUTPUT_END:avr_m08_logger -->

---

## اشتباهات رایج

> [!CAUTION]
> 1. **فراخوانی Function Pointer بدون بررسی `NULL`:** در AVR باعث پرش به آدرس `0x0000` و ریست شدن میکروکنترلر می‌شود.
> 2. **خواندن هم‌زمان چند عضو از یک `union`:** در `SystemEvent` یا `DeviceCommand` فقط عضوی معتبر است که مطابق فیلد `type` آخرین بار نوشته شده است.
> 3. **استفاده از `malloc` در الگوهای Factory یا Callback:** در میکروکنترلرها به‌جای `malloc` از استخر ایستا (`static`) و ساختارهای ثابت استفاده کنید.
> 4. **قرار دادن `delay` یا `usleep` داخل Callback:** منطق Callback باید سریع و غیرمسدودکننده باشد.
> 5. **جا انداختن `va_end(args)` در توابع `<stdarg.h>`:** همیشه پس از `va_start`، کار را با `va_end` ببندید.

---

## تمرین‌ها

### الف) تمرین‌های جدول توابع و Function Pointer Array

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **ماشین‌حساب با جدول توابع:** تعریف `typedef bool (*MathOpFn)(int32_t a, int32_t b, int32_t *outResult);` برای چهار عمل اصلی. | کنترل تقسیم بر صفر (`b == 0`) و نامعتبر بودن کد عملیات. | ۳ |
| **۲** | **جدول دستورات سیستم (`runSystemCommand`):** اجرای عملیات مختلف سیستم بر اساس اندیس دستور از جدول Function Pointer. | کنترل `cmdIdx >= tableLen` و `NULL` بودن خانه جدول. | ۴ |
| **۳** | **خط لوله پردازش مرحله‌ای (`runPipeline`):** اجرای ترتیبی چند تابع پردازشی روی یک مقدار و توقف فوری در صورت شکست یکی از مراحل. | چک `NULL` برای آرایه توابع و هر خانه آن. | ۴ |
| **۴** | **سیاست افزایش حقوق کارمند (`Employee`):** نگهداری اشاره‌گر به تابع افزایش حقوق داخل ساختار `Employee` و اعمال آن روی باسابقه‌ترین کارمند. | ارسال آرایه با اشاره‌گر و بررسی `raisePolicy != NULL`. | ۵ |

### ب) تمرین‌های Callback و مدیریت رویداد (بدون `malloc` و `delay`)

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۵** | **پیمایش آرایه با Callback (`forEachInt`):** اعمال یک تابع Callback روی تمام اعضای آرایه و مدیریت رویداد کلیدهای A و B. | بررسی `arr == NULL` و `visitor == NULL`. | ۳ |
| **۶** | **کنترل دما در چند اتاق + حالت شب (`RoomController`):** تعریف اتاق نشیمن (آستانه `26°C`) و اتاق خواب (آستانه `24°C`) با قابلیت غیرفعال کردن Callback اتاق خواب در حالت شب (`setNightMode`). | بدون هیچ `delay` و با چک `callbackEnabled` و `!= NULL`. | ۴ |
| **۷** | **سنسور دوآستانه‌ای گلخانه و هشدار آتش (`DualThresholdSensor`):** دو Callback مجزا برای کمتر از کمینه (`onLow`) و بیشتر از بیشینه (`onHigh`). | تمام ساختارها ایستا و متعلق به فراخواننده. | ۶ |
| **۸** | **سطوح هشدار ماشین صنعتی (`dispatchMachineAlert`):** جدول Handler برای سه سطح عادی، هشدار و خطرناک (`AlertLevel`) جهت واکنش فوری در وضعیت خطر. | اعتبارسنجی محدوده `enum AlertLevel`. | ۷ |

### ج) تمرین‌های `union`، Factory ایستا و Logger

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۹** | **واحد کنترل دستگاه‌ها (`DeviceCommand`):** مدیریت دستورات فن (سرعت) و پمپ (دبی و فشار) با `enum` + `union`. | خواندن **فقط** عضو مطابق با `cmd->type`. | ۵ |
| **۱۰** | **کارخانه درایور سنسور بدون `malloc` (`createStaticSensor`):** بازگرداندن اشاره‌گر به درایورهای ایستا برای گذرگاه‌های I2C، SPI، UART و Analog. | بدون `malloc`؛ کنترل `bus >= BUS_COUNT`. | ۵ |
| **۱۱** | **توسعه لاگر با سطح `LOG_WARN` و تست `LOG_ENABLED == 0`:** اطمینان از اینکه در حالت `LOG_ENABLED == 0` حتی عبارت `++counter` داخل `LOG_INFO` اجرا نمی‌شود. | بدون هشدار کامپایلر در هر دو حالت `0` و `1`. | ۴ |

---

## چک‌لیست مرور نهایی دوره

- [ ] هر فراخوانی Function Pointer یا Callback پیش از اجرا با `!= NULL` چک می‌شود.
- [ ] هیچ `union` بدون Tag یا روی عضو غیرفعال خوانده نمی‌شود.
- [ ] ماکروهای لاگر با `-std=c11 -pedantic` بدون پسوند GNU کامپایل می‌شوند و در `LOG_ENABLED == 0` هیچ کدی تولید نمی‌کنند.
- [ ] در هیچ درایوری از `malloc` یا `delay` مسدودکننده استفاده نشده است.

</div>
