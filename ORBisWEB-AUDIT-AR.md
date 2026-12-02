# تقرير تدقيق OrbisWeb وقرار دمجه في CHLOME

**تاريخ التدقيق:** 2026-12-02  
**المستودع المفحوص:** `https://github.com/iHaiDeeZ/OrbisWeb`  
**النسخة المفحوصة:** `v1.07`، commit `5fd69213bb8f3a7174dc4cef7ed125ca0eff6de9`

## الخلاصة التنفيذية

OrbisWeb مرشح حقيقي وليس مجرد واجهة HTML أو ملف حشو. المستودع المستنسخ يحتوي على تطبيق PS4 مصدره 59 ملفاً، وطبقات بناء واعتماديات، و55 patch مخصصاً لـ WebKit، وملفات بناء لـ GLib وlibsoup وOpenSSL وMesa/Zink وGStreamer وFFmpeg وDawn وخطوط وشهادات TLS. كما توجد Release معلنة باسم `OrbisWeb-v01.07.pkg` بحجم `660,340,736` بايت.

لكن هذا لا يثبت أن CHLOME أصبح متصفحاً كاملاً، ولا يثبت توافق OrbisWeb مع Firmware 11.02. لا يمكن نسخ الـPKG أو تغيير اسمه إلى CHLOME واعتباره دمجاً؛ ذلك سيكسر هوية التطبيق، ويتجاوز مراجعة الترخيص، ولا يثبت التكامل مع كود CHLOME.

## ما تم فحصه

تم استنساخ المستودع والتحقق من commit وملفات الجذر وشجرة `app/` و`scripts/` و`patches/` و`tests/`. وجد الفحص `app/CMakeLists.txt` الذي يربط UI وWebProcess وNetworkProcess واعتماديات WebKit، و`app/package.sh` الذي يدرج `eboot.bin` وعمليات WebKit وICU والخطوط وCA bundle والموارد ثم يستدعي `make-pkg.sh`. وُجدت أيضاً patches فعلية لـ WebKit وMesa وDawn وps4-kit، وليست إشارات README فقط.

توضح ملفات البناء أن المشروع يعتمد على بيئة خاصة باسم `ps4-kit` وعلى OpenOrbis C runtime، ويدمج WebKit 2.54.2 من مصدر خارجي مع patches، ويبني نسختين من WebKit. كما أن حجم الـPKG المنشور يتوافق مبدئياً مع وجود محرك واعتماديات كبيرة، لكنه لم يُنزّل أو يُفتح محلياً في هذا التدقيق، لذلك لا نستخدم حجم الإصدار وحده كدليل على اكتمال كل ميزة.

## اختبار البناء في بيئة CHLOME الحالية

تم تشغيل:

```sh
WISP=/home/ubuntu/orbisweb-audit WB=/tmp/orbisweb-build bash app/build.sh
```

والنتيجة الفعلية كانت فشلاً مبكراً لأن السكربت يتوقع بيئة خاصة:

```text
app/build.sh: line 8: /home/ubuntu/wisp/scripts/env.sh: No such file or directory
exit code: 1
```

هذا اختبار بيئة، وليس حكماً بأن مصدر OrbisWeb لا يُبنى مطلقاً. لكنه يثبت أن البناء لم يحدث في sandbox الحالية، ولم ينتج WebKit أو binaries أو PKG من المصدر هنا. البناء الموثق في README يتطلب WSL x86-64 و`ps4-kit` وشجرة `wisp-build` كبيرة، بينما جلسة CHLOME الحالية sandbox ARM64 ولا تحتوي تلك البيئة المكتملة.

## الميزات والقيود التي يجب عدم إخفائها

README و`docs/DESIGN.md` يدعيان HTML/CSS/JavaScript وTLS وJIT وWebAssembly وWebGL ووسائط وYouTube، لكن سجل التصميم نفسه يذكر قيوداً على PS4، منها أن Service Workers وShared Workers معطلة في الإعداد الموصوف، وأن WebGPU يحتاج طبقة Dawn مخصصة، وأن بعض مسارات الرسوميات والوسائط والذاكرة شديدة الحساسية. كما يذكر الاختبار على PS4 Pro Firmware 14.00 وPS4 Firmware 13.52 فقط؛ لا يوجد إثبات في المصدر لتوافق Firmware 11.02.

لذلك لا يجوز حتى الآن إعلان أن Google أو YouTube أو كل JavaScript تعمل على CHLOME، ولا يجوز إعلان توافق 11.02، ولا يجوز استخدام نجاح GitHub Release أو GitHub Actions بديلاً عن اختبار جهاز فعلي.

## الترخيص

المستودع يعلن GPL-2.0-or-later للتطبيق، ويشير إلى تراخيص متعددة للمكونات: WebKit LGPL/BSD، Mesa MIT، Dawn Apache-2.0، Skia/ANGLE BSD، GStreamer وFFmpeg LGPL، aria2 GPL، وخطوط بتراخيص OFL/Apache. أي دمج داخل CHLOME يتطلب إبقاء إشعارات التراخيص وتوفير مصدر العمل المشتق ومتطلبات GPL عند توزيع binaries. لا يتم نسخ OrbisWeb أو تغيير اسمه أو إدراج binaries منه في CHLOME قبل إعداد خطة ترخيص واضحة وموافقة المستخدم على اعتماد هذا الأساس.

## القرار الحالي

تم تسجيل OrbisWeb كمرشح محرك حقيقي قابل للتحقيق، وليس كميزة مدمجة. بقي CHLOME Native Shell مستقراً وصادقاً بشأن حدوده. الخطوة الصحيحة التالية هي توفير بيئة بناء x86-64 مكتملة، تثبيت commitات ps4-kit المشار إليها، تنزيل كل مصادر الاعتماديات والتحقق من checksums، ثم تنفيذ مراحل منفصلة: بناء WebKit، smoke test لصفحة محلية، اختبار TLS، اختبار JavaScript، اختبار Google، اختبار YouTube/media، وبعدها فقط دراسة نقل واجهة CHLOME وTitle ID وPARAM.SFO إلى منتج مشتق مع متطلبات GPL.

حتى اكتمال هذه السلسلة وتشغيلها على PS4 فعلياً، إصدار CHLOME لا يزال:

```text
CHLOME Native Shell / Browser Engine Pending
```
