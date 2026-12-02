# CHLOME — نسخة تثبيت وتشغيل أولية لـ PS4

هذه النسخة تركز على المشكلة الأساسية في النسخة السابقة: إنتاج حزمة OpenOrbis صحيحة وتطبيق native لا يغلق فور التشغيل قبل إضافة محرك متصفح. التطبيق الحالي يعرض واجهة CHLOME native باستخدام framebuffer برمجي، ويقرأ DualShock 4، ويحفظ السجل والمفضلة محلياً. ما زال **ليس WebKit أو Chromium مضمناً**، ولا ينفذ HTML/CSS/JavaScript الكامل أو HTTPS داخل CHLOME.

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

## حدود الإصدار

لا توجد حالياً مكتبة TLS مدمجة، ولا محرك layout/CSS/JavaScript، ولا تنزيل ملفات حقيقي. جالب HTTP ووضع القراءة النصية موجودان ككود محدود، لكن معظم المواقع الحالية تستخدم HTTPS. زر تفويض متصفح النظام موجود في الكود لكنه غير مثبت على جهاز فعلي، وهو تفويض إلى تطبيق Sony وليس دمج WebKit داخل CHLOME.

OpenOrbis نفسه لا يوفر محرك متصفح PS4 قابلاً لإعادة التوزيع. توثيق OpenOrbis الرسمي يحدد أن الحزمة تحتاج `icon0.png` و`param.sfo` و`eboot.bin`، ويوضح أن ملفات التطبيق الإضافية يجب إدراجها في الصورة. راجع [Building Homebrew](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/docs/MD/Building%20Homebrew.md) و[OpenOrbis v0.5.4](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/releases/tag/v0.5.4). للمقارنة، يستخدم قالب [Kravickas/PS4-apps](https://github.com/Kravickas/PS4-apps) نفس سلسلة OpenOrbis و`create-fself` و`PkgTool.Core`.

الملفات الأصلية للمشروع مرخصة MIT. لا تُضمّن هذه النسخة ملفات Sony الخاصة أو مفاتيح توقيع أو محرك متصفح مملوكاً.
