# CHLOME Browser Engine — منفذ مشتق من OrbisWeb

هذا المجلد هو مصدر محرك CHLOME الحقيقي المشتق من OrbisWeb v1.07، وليس نسخة من الحزمة الثنائية فقط. تم الاحتفاظ بمحرك WPE WebKit وJavaScriptCore واعتماديات Mesa/Zink وOpenSSL وGStreamer وFFmpeg وDawn وaria2 وlibarchive وخطوط وشهادات TLS.

## ما تم تغييره إلى CHLOME

تم تغيير الاسم الظاهر في التطبيق إلى CHLOME، وتغيير هوية التغليف إلى:

```text
TITLE      = CHLOME
TITLE_ID   = CHLM00001
CONTENT_ID = IV0000-CHLM00001_00-CHLOMEBROWSER001
DATA PATH  = /data/CHLOME
```

تم تغيير اسم ملف الحزمة الناتج إلى `CHLOME-vXX.YY.pkg` وتغيير URI الداخلي الظاهر إلى `chlome://`. بقيت رموز `wisp_*` وبعض أسماء العمليات الداخلية كما هي لأنها جزء من واجهات الربط بين UI وWebProcess وNetworkProcess، وتغييرها عشوائياً قد يكسر IPC أو الربط.

## البناء

المحرك لا يُبنى بواسطة Makefile الـ Native Shell القديم في جذر CHLOME. يحتاج إلى بيئة ps4-kit وOpenOrbis x86-64 كاملة، وذاكرة ومساحة كبيرة لبناء WebKit والاعتماديات. من داخل WSL/Linux x86-64:

```sh
cd /path/to/chlome-/browser-engine
export WISP="$PWD"
bash scripts/setup-tree.sh
bash scripts/build-deps.sh
bash scripts/build-mesa.sh
bash scripts/build-media.sh
bash scripts/build-webkit.sh
bash scripts/pack-webkit.sh
WISP_WEBKIT_JIT=1 bash scripts/build-webkit.sh
WISP_WEBKIT_JIT=1 bash scripts/pack-webkit.sh
WISP_VERSION=01.00 bash app/build.sh
```

هذه الأوامر تبني المحرك والاعتماديات من المصدر؛ لا تستخدم ملفات حشو للوصول إلى حجم معين. لا يمكن اعتبارها ناجحة في sandbox الحالية لأن ps4-kit وشجرة Wisp-build غير متوفرين هنا.

## الاختبارات المطلوبة قبل الإعلان عن النجاح

يجب فحص ELF/OELF وPARAM.SFO وGP4 وPKG، ثم تثبيت `CHLOME-v01.00.pkg` على PS4 فعلي. بعد ذلك يجب فتح صفحة محلية لاختبار HTML/CSS/JavaScript، واختبار HTTPS وشهادات TLS، ثم Google والبحث، ثم YouTube والصوت والفيديو، ثم DualShock 4 والتنزيلات. توافق Firmware 11.02 غير مثبت حتى ينفذ هذا الاختبار على جهاز بذلك الإصدار.

## الترخيص والأصل

هذا عمل مشتق من OrbisWeb v1.07 المرخص تحت GPL-2.0-or-later، مع مكونات تحت LGPL/BSD/MIT/Apache/OFL وتراخيصها الخاصة. تم إبقاء ملف `LICENSE` وملفات patches واعتمادات المصدر داخل هذا المجلد. عند توزيع PKG مشتق يجب توزيع المصدر المقابل وإشعارات التراخيص وفق GPL، ولا يجوز تقديم CHLOME على أنه مشروع Sony أو WebKit مملوك منها.
