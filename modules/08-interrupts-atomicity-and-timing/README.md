<div dir="rtl">

# ماژول ۰۸: وقفه‌ها (`ISR`)، اتمیسیتی، بافر حلقوی `ISR ↔ Main` و تایمر `1 ms`

## خب دوستان، چرا `volatile` به‌تنهایی توی وقفه‌ها کافی نیست؟

توی ماژول ۰۷ یاد گرفتیم که هر متغیری بین `main` و وقفه (`ISR`) مشترک باشه باید `volatile` داشته باشه تا کامپایلر کشش نکنه. حالا فرض کنید یه تایمر سخت‌افزاری هر ۱ میلی‌ثانیه وقفه می‌زنه و `volatile uint32_t systemTickMs` رو یکی زیاد می‌کنه تا ما توی `main` زمان رو بدون `delay` اندازه بگیریم.

اینجا روی میکروکنترلر **۸ بیتی مثل AVR** یه باگ خیلی موذیانه و ترسناک رخ میده که شاید سالی یه بار هم تکرار بشه، اما همون یه بار کل دستگاه رو به هم می‌ریزه!

فکر کنید `systemTickMs` الان مقدارش `0x000000FF` (۲۵۵) هست. پردازنده ۸ بیتی AVR برای خوندن این عدد ۴ بایتی باید **۴ تا دستور مجزا** اجرا کنه:
1. بایت اول (`0xFF`) رو از RAM می‌خونه.
2. **دقیقاً همین وسط** وقفه `Timer0` سر می‌رسه! `ISR` مقدار `systemTickMs` رو می‌کنه `0x00000100` (۲۵۶).
3. وقفه تموم میشه، `main` برمی‌گرده و ۳ بایت بعدی (`0x00, 0x00, 0x01`) رو می‌خونه!
4. عددی که `main` تحویل می‌گیره میشه **`0x000001FF` (۵۱۱)** به‌جای ۲۵۵ یا ۲۵۶! یه پرش ناگهانی ۲۵۵ میلی‌ثانیه‌ای از ناکجاآباد!

به این فاجعه میگن **خواندن پاره‌شده (`Torn Read`)**. کلیدواژه `volatile` فقط جلوی بهینه‌ساز کامپایلر رو می‌گیره؛ اما **اتمیسیتی (Atomic بودن دسترسی)** رو تضمین نمی‌کنه!

---

## ۱. بخش بحرانی (`Critical Section`) در AVR و ARM Cortex-M / STM32

برای اینکه یه متغیر چندبایتی رو سالم بخونیم یا بنویسیم، باید فقط برای چند سیکلِ کوتاه وقفه‌ها رو ببندیم، کپی بگیریم و وضعیت قبلی رو برگردونیم ([critical_section.h](./examples/critical_section.h)):

<div dir="ltr">

```text
Main loop                         Interrupt (ISR)
   |
   |-- criticalSectionEnter()     (Save SREG/PRIMASK & disable IRQs)
   |-- uint32_t snap = sysTickMs; (Atomic 4-byte copy, NO tear possible!)
   |-- criticalSectionExit(saved) (Restore previous IRQ state!)
   |
   |  (Any pending IRQ now fires safely right here)
```

</div>

> [!NOTE]
> **نکته معماری ARM Cortex-M / STM32 (تفاوت ۸ بیتی و ۳۲ بیتی + DMA):**
> 1. **خواندن تکی `uint32_t`:** روی **ARM Cortex-M (۳۲ بیتی)** یک دستور `LDR` تراز‌شده، کل ۳۲ بیت رو توی یک چرخه می‌خونه؛ پس صرفاً خوندن یک `uint32_t` مثل AVR دچار Torn Read نمیشه.
> 2. **پس چرا باز هم Critical Section لازمه؟** به محض اینکه عملیات **Read-Modify-Write** داشته باشید (مثل `counter++`، یا آپدیت هم‌زمان `head`/`tail`/`count` در بافر حلقوی، یا خواندن ساختار ۶۴بیتی / چندفیلدی)، یک وقفه NVIC با اولویت بالاتر باز هم وسطش میاد و خرابش می‌کنه! توی ARM به‌جای `SREG` از **`__get_PRIMASK()` / `__disable_irq()` / `__set_PRIMASK()`** (یا دستورات سخت‌افزاری `LDREX`/`STREX`) استفاده می‌کنیم.
> 3. **نکته DMA روی STM32:** اگه بافر رو با واحد **DMA** شریک هستید، بستن وقفه جلوی DMA رو نمی‌گیره! در STM32 علاوه‌بر بافر چرخشی یا Double-Buffer، از مانع حافظه **`__DMB()`** استفاده میشه تا ترتیب نوشتن/خواندن CPU و DMA به هم نریزه.

---

## ۲. بافر حلقوی تک‌تولیدکننده/تک‌مصرف‌کننده (`SPSC Ring Buffer`) برای `ISR ↔ Main`

یه قانون طلایی توی سیستم‌های نهفته اینه: **توی `ISR` هیچ‌وقت کار سنگین یا `printf` انجام ندید!** کار `ISR` فقط اینه که بایت ورودی UART یا رویداد رو سریع بندازه توی یه بافر حلقوی (`spscRingPushFromIsr`) و بلافاصله بیاد بیرون؛ بعد `main` سر فرصت با `spscRingPopFromMain` برش می‌داره و پردازشش می‌کنه ([spsc_ring.h](./examples/spsc_ring.h) / [spsc_ring.c](./examples/spsc_ring.c)).

---

## ۳. تایمر تیک `1 ms` و تله سرریز شمارنده (`Wraparound-Safe Subtraction`)

به‌جای اینکه توی حلقه اصلی `_delay_ms(10)` بذاریم و کل CPU رو بخوابونیم، یه تایمر سخت‌افزاری رو طوری تنظیم می‌کنیم که هر **۱ میلی‌ثانیه** وقفه بزنه و `sysTickIsrAdvance(1U)` رو صدا کنه:
- روی **AVR (ATmega328P @ 16 MHz):** `Timer0` در مد CTC با Prescaler 64 و `OCR0A = 249` دقیقاً هر `1 ms` وقفه می‌زنه ([avr/avr_main.c](./avr/avr_main.c)).
- روی **ARM Cortex-M / STM32:** تمام تراشه‌های Cortex-M یک تایمر استاندارد داخلی به اسم **`SysTick`** دارن که با یک خط `SysTick_Config(SystemCoreClock / 1000U)` دقیقاً تیک `1 ms` تولید می‌کنه.

**تله سرریز `49.7` روزه:** شمارنده `uint32_t` بعد از حدود ۴۹/۷ روز برمی‌گرده به `0`. اگه بنویسید `if (nowMs >= startMs + timeoutMs)`، نزدیک سرریز `startMs + timeoutMs` سرریز میشه و شرط خراب میشه! اما با **تفریق بدون علامت**:

<div dir="ltr">

```c
/* حتی وقتی nowMs از 0xFFFFFFFF رد بشه و برگرده به 0x00000003، اختلاف دقیق می‌مونه! */
uint32_t elapsed = (uint32_t)(nowMs - startMs);
```

</div>

خروجی واقعی دمو روی Host ([m08_atomicity_and_tick_demo.c](./examples/m08_atomicity_and_tick_demo.c)):

<!-- OUTPUT_START:m08_atomicity_and_tick_demo -->
<div dir="ltr">

```text
Tick wraparound: start=0xFFFFFFFC now=0x00000003 elapsed=7 ms
SPSC ring count before pop: 3
SPSC popped bytes: A1 B2 C3
```

</div>
<!-- OUTPUT_END:m08_atomicity_and_tick_demo -->

خروجی شبیه‌سازی‌شده با تایمر واقعی `Timer0` روی `ATmega328P` ([avr/avr_main.c](./avr/avr_main.c) در `simavr`):

<!-- OUTPUT_START:avr_m08_timer_tick -->
<div dir="ltr">

```text
AVR Timer0 Tick: elapsed=5 ms, rx=A1 B2
```

</div>
<!-- OUTPUT_END:avr_m08_timer_tick -->

---

## اشتباهاتی که باید مراقبشان باشید

> [!CAUTION]
> 1. **بسنده کردن به `volatile` برای متغیرهای چندبایتی در ISR:** روی AVR هشت‌بیتی خواندن `volatile uint16_t` یا `volatile uint32_t` بدون Critical Section دچار Torn Read می‌شود.
> 2. **زدن مستقیم `sei()` در انتهای بخش بحرانی:** اگر تابع شما از درون یک بخش بحرانی دیگر (یا از داخل ISR) صدا زده شود، `sei()` ناگهان وقفه‌ها را زودتر از موعد باز می‌کند! همیشه مقدار قبلی `SREG` (یا `PRIMASK` در ARM) را ذخیره و بازگردانی کنید.
> 3. **جمع زدن تایم‌آوت (`now >= start + timeout`):** همیشه از تفریق `(uint32_t)(now - start) >= timeout` استفاده کنید تا سرریز ۴۹روزه باگ نسازد.
> 4. **چاپ `printf` یا `delay` داخل `ISR`:** وقفه باید در حد چند میکروثانیه تمام شود.

---

## تمرین‌ها

| شماره | سوال و نیازمندی | نکات و شرایط مرزی | بارم |
|---|---|---|---|
| **۱** | **خواندن و نوشتن اتمیک ساختار سنسور (`AtomicSensorSample`):** ذخیره و بازیابی هم‌زمان `(uint32_t timestampMs, int16_t rawSample)` با محافظت Critical Section. | جلوگیری از Torn Read بین دو فیلد و بررسی `NULL`. | ۳ |
| **۲** | **بررسی انقضای مهلت زمانی (`hasTimeoutExpired`):** `bool hasTimeoutExpired(uint32_t startTickMs, uint32_t nowTickMs, uint32_t timeoutMs);` | تست دقیق در عبور از مرز `UINT32_MAX` به `0` و حالت `timeoutMs == 0U`. | ۳ |
| **۳** | **صف رویداد `ISR ↔ Main` با شمارش سرریز (`IsrEventQueue`):** پیاده‌سازی صف حلقوی ثابت ۸تایی برای رویدادهای `{ uint8_t eventCode; uint16_t payload; }` با شمارش `droppedCount` هنگام پر بودن. | حفاظت اتمیک با `critical_section` و ایمن در برابر `NULL`. | ۵ |
| **۴** | **تایمر نرم‌افزاری دوره‌ای و تک‌باره (`SoftTimer`):** توابع `softTimerStart`، `softTimerStop` و `bool softTimerPoll(SoftTimer *t, uint32_t nowMs);` بدون هیچ `delay`. | پشتیبانی از هر دو حالت `oneShot` و دوره‌ای، و ایمن روی سرریز `nowMs`. | ۵ |

---

## چک‌لیست مرور پیش از رفتن به ماژول بعد

- [ ] می‌دانم چرا `volatile` به‌تنهایی روی AVR جلوی Torn Read را نمی‌گیرد و از الگوی Save/Restore برای Critical Section استفاده می‌کنم.
- [ ] هرگز inside `ISR` از `printf` یا `delay` استفاده نمی‌کنم؛ فقط بافر حلقوی یا پرچم را به‌روز می‌کنم.
- [ ] تمام محاسبات زمان غیرمسدودکننده را با تفریق ایمن `(uint32_t)(now - start)` می‌نویسم.
- [ ] تفاوت پیاده‌سازی این ماژول را در AVR (`SREG`, `Timer0`) و ARM Cortex-M/STM32 (`PRIMASK`, `SysTick`, `__DMB()`) می‌شناسم.

</div>
