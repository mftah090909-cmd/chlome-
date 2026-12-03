# CHLOME — نسخة تثبيت وتشغيل أولية لـ PS4

هذه النسخة تحتوي الآن على مصدر محرك متصفح حقيقي مشتق من OrbisWeb/WPE WebKit داخل `browser-engine/`. أما جذر المشروع القديم فما زال يحتوي Native Shell المستقر كمسار منفصل. محرك CHLOME المشتق يضم WebKit/JavaScriptCore واعتماديات TLS وMesa ووسائط، لكنه لم يُبنَ في هذه البيئة ولم يُختبر على PS4 فعلياً بعد.

تم تدقيق مرشح حقيقي هو [OrbisWeb](https://github.com/iHaiDeeZ/OrbisWeb): يحتوي المصدر على WebKit/WPE وpatches واعتماديات PS4، وتوجد له حزمة Release معلنة بحجم يقارب 660MB. تم إدخال مصدره المعدّل إلى `browser-engine/` باسم CHLOME، لكن **لم يُبنَ في بيئة هذه الجلسة ولم يُختبر على PS4 أو Firmware 11.02**؛ لذلك لا نعدّ حجم Release الخارجي دليلاً على نجاح حزمة CHLOME. التفاصيل والاختبار الفعلي موجودان في [`ORBisWEB-AUDIT-AR.md`](ORBisWEB-AUDIT-AR.md).

تم الآن نسخ المصدر المرخص إلى [`browser-engine/`](browser-engine/) وإعادة تسمية هوية البناء إلى CHLOME: `CHLM00001` و`IV0000-CHLM00001_00-CHLOMEBROWSER001` ومسار بيانات `/data/CHLOME`. التفاصيل وأوامر البناء في [`browser-engine/CHLOME-PORT-AR.md`](browser-engine/CHLOME-PORT-AR.md). هذا دمج مصدر حقيقي، وليس دليلاً على نجاح البناء أو ضمان التوافق قبل تشغيل سلسلة البناء واختبار الجهاز.

وثيقة متطلبات المستخدم الكاملة ومعايير قبول المتصفح موجودة في [`USER-REQUIREMENTS-AR.md`](USER-REQUIREMENTS-AR.md)، وملف التسليم الرئيسي يربطها بخطة التطوير في [`CLAUDE-HANDOFF.md`](CLAUDE-HANDOFF.md).

## ما تم إصلاحه

- إصلاح مسار Makefile ليتبع عينات OpenOrbis v0.5.4 في `create-fself` و`PkgTool.Core` و`create-gp4`.
- تغيير قيمة `--paid` إلى `0x3800000000000011` المطابقة لعينات `hello_world` و`input` و`graphics` في OpenOrbis.
- استخدام أداة `create-gp4` الرسمية في مسار بناء PKG بدلاً من الاعتماد على مولّد XML مخصص.
- تحسين تهيئة VideoOut: تخصيص framebuffer متصل، محاذاة 2 MiB، صلاحيات CPU/GPU، ضبط تنسيق scan-out كما في عينة graphics، وضبط 60Hz.
- منع إغلاق التطبيق لمجرد عدم وجود يد تحكم متصلة؛ سيبقى التطبيق يعرض الواجهة، وتعود الإدخالات بعد توفر handle صالح.
- إضافة `/data/CHLM00001/boot.log` لتسجيل مراحل الإقلاع وسبب فشل Pad أو Video أو App.
- إضافة تحقق في GitHub Actions من ELF وOELF و`eboot.bin` و`param.sfo` وGP4 وPKG ومسارات الملفات الأساسية.
- حذف خطوة `libssl1.1` التخمنية من CI؛ لم تكن مثبتة كاعتماد فعلي لـ PkgTool وكانت تخفي سبب الفشل الحقيقي.

## الهوية ومسارات الحزمة

```text
TITLE      = CHLOME
TITLE_ID   = CHLM00001
CONTENT_ID = IV0000-CHLM00001_00-CHLOMEBROWSER001
```

الملفات الأساسية داخل صورة الحزمة هي:

```text
sce_sys/icon0.png
sce_sys/param.sfo
sce_sys/about/right.sprx
eboot.bin
```

يُنشأ `param.sfo` و`eboot.bin` و`right.sprx` وPKG أثناء البناء ولا تُخزّن أدوات OpenOrbis الثنائية في المستودع.

## الفحص المحلي

فحص منطق المضيف:

```sh
bash tools/hostcheck/run.sh
```

هذا الفحص يستخدم g++ وmock headers، لذلك يثبت منطق الواجهة والتخزين واستخراج HTML فقط، ولا يثبت عمل PS4.

لترجمة وربط ELF حقيقي باستخدام OpenOrbis:

```sh
export OO_PS4_TOOLCHAIN=/path/to/OpenOrbis/PS4Toolchain
make build/chlom.elf CC=clang CXX=clang++ LD=ld.lld
```

لإنشاء PKG على Linux x86_64 أو داخل GitHub Actions:

```sh
mkdir -p sce_sys/about
cp "$(find "$OO_PS4_TOOLCHAIN" -name right.sprx -print -quit)" sce_sys/about/right.sprx
make CC=clang CXX=clang++ LD=ld.lld
```

يجب عدم اعتبار نجاح Make أو GitHub Actions اختباراً على جهاز PS4. يلزم تثبيت الحزمة على جهاز متوافق مع بيئة homebrew وتسجيل النتيجة، ثم قراءة `/data/CHLM00001/boot.log` عند الفشل.

## GitHub Actions من الهاتف

1. افتح مستودع `mftah090909-cmd/chlome-` في تطبيق GitHub أو المتصفح.
2. افتح **Actions** ثم workflow باسم **Build CHLOME PS4**.
3. اختر **Run workflow** من فرع `main`.
4. انتظر نجاح job `hostcheck` ثم job `build`.
5. افتح التشغيل الناجح، ثم نزّل artifact باسم `CHLOME-PS4-Package`.
6. اختبر PKG على PS4 فعلياً. إذا لم يعمل، لا تعتمد على نجاح Actions؛ استخرج سجل الإقلاع من `/data/CHLM00001/boot.log`.

## تحسينات الواجهة والتنزيل في هذا التحديث

- تم تحديث واجهة `browser-engine` إلى هوية CHLOME داكنة بلون كحلي/سماوي، مع شريط علوي دقيق، مؤشر تبويب نشط، حدود أوضح لشريط العنوان، ومؤشر HTTPS مرئي.
- تم توحيد صفحات Settings ومدير التنزيلات مع نفس التصميم، من دون إضافة مكتبات رسومية جديدة أو تغيير مسار WPE/WebKit.
- أصبح aria2 يستخدم افتراضياً 12 اتصالاً للملف، مع بقاء الحد الأقصى 16، ورفع الحد الأدنى لتقسيم الملف إلى 2MiB لتقليل الاتصالات الصغيرة. الاتصالات المتعددة لا تضمن سرعة أعلى إذا كان الخادم لا يدعم Range أو كانت الشبكة/الخادم هو عنق الزجاجة.
- الاستئناف الحقيقي محفوظ عبر `continue` وملف session وفحص الأجزاء، بينما لم يتم الادعاء بإمكانية تنزيل ألعاب Sony المحمية أو تجاوز قيود خوادمها.

تم التحقق من `bash -n` لسكربتات البناء و`git diff --check`، كما نجحت اختبارات `test_html_extract` و`test_store` المضيفة. لم يُبنَ محرك PS4 في هذه البيئة ولم تُختبر الواجهة أو aria2 على جهاز PS4 فعلي.

## حدود الإصدار

مسار المشروع القديم ما زال محدوداً، أما `browser-engine/` فيحتوي مصدر WPE/WebKit وJavaScriptCore وTLS وaria2 ووسائط حقيقية مشتقة من OrbisWeb، لكنه لم يُبنَ في هذه البيئة ولم يُختبر على جهاز PS4. لذلك لا يجوز اعتبار وجود المصدر أو نجاح اختبارات المضيف دليلاً على تشغيل Google/YouTube أو توافق Firmware 11.02 قبل بناء الحزمة واختبارها فعلياً.

OpenOrbis نفسه لا يوفر محرك متصفح PS4 قابلاً لإعادة التوزيع. توثيق OpenOrbis الرسمي يحدد أن الحزمة تحتاج `icon0.png` و`param.sfo` و`eboot.bin`، ويوضح أن ملفات التطبيق الإضافية يجب إدراجها في الصورة. راجع [Building Homebrew](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/docs/MD/Building%20Homebrew.md) و[OpenOrbis v0.5.4](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4). للمقارنة، يستخدم قالب [Kravickas/PS4-apps](https://github.com/Kravickas/PS4-apps) نفس سلسلة OpenOrbis و`create-fself` و`PkgTool.Core`.

لا يجوز تكبير PKG بملفات حشو للوصول إلى 300MB. الحجم المستهدف يجب أن يأتي من WebKit/JavaScriptCore وTLS وMesa ووسائط وخطوط واعتماديات مبنية فعلياً، مع اختبار تشغيلها. OrbisWeb يثبت أن هذا المسار ممكن من حيث وجود مصدر ومخطط بناء، لكنه لا يغني عن إعادة البناء والربط والتغليف والاختبار داخل هوية CHLOME.

الملفات الأصلية للمشروع مرخصة MIT. لا تُضمّن هذه النسخة ملفات Sony الخاصة أو مفاتيح توقيع أو محرك متصفح مملوكاً.
