# تقرير اختبار CHLOME — إصلاح التشغيل والتغليف

## النتيجة المختصرة

النسخة المرفقة لم تكن تحتوي على `PARAM.SFO` أو `EBOOT.BIN` أو PKG، لذلك لم يكن من الممكن اعتبارها حزمة PS4 قابلة للتشغيل. بعد الإصلاح، نجح فحص المضيف، ونجحت ترجمة وربط المصدر باستخدام OpenOrbis v0.5.4 محلياً حتى إنتاج ELF بصيغة PIE x86-64. لم أتمكن من إثبات تشغيل التطبيق على PS4 فعلي من هذه البيئة، ولا أضع هذا الادعاء في التقرير.

## سبب فشل النسخة السابقة

1. ملف ZIP كان يحتوي على المصدر و`icon0.png` فقط داخل `sce_sys`؛ لم يكن فيه `sce_sys/param.sfo` أو `eboot.bin` أو PKG سابق لفحصه.
2. مسار Makefile كان يستخدم قيمة `--paid 0x3100000000000001`، بينما عينات OpenOrbis v0.5.4 المرجعية تستخدم `0x3800000000000011`.
3. مسار بناء GP4 كان يستخدم مولّداً مخصصاً. استُبدل في مسار البناء بأداة OpenOrbis الرسمية `create-gp4` المطابقة لعينات SDK.
4. تهيئة VideoOut لم تكن مطابقة لمسار عينة OpenOrbis: كانت تخصص كل buffer بشكل منفصل، ولا تضبط معدل القلب إلى 60Hz. أُعيدت إلى تخصيص متصل ومحاذاة 2 MiB وصلاحيات mapping وتهيئة scan-out المرجعية.
5. فشل `PadInput::Init` كان ينهي التطبيق إذا لم يُفتح handle ليد التحكم. عُدّل ذلك حتى لا يغلق التطبيق قبل عرض واجهته عند غياب يد أو انقطاعها.
6. لم تكن هناك سجلات إقلاع دائمة. أضيف `boot.log` في `/data/CHLM00001/` مع مراحل Pad وVideo وApp.

## ما تم تشغيله فعلياً

### 1. Host-check

الأمر:

```sh
bash tools/hostcheck/run.sh
```

النتيجة الفعلية:

- اختبار استخراج HTML: نجحت كل assertions المسجلة.
- اختبار التخزين: نجحت كل assertions المسجلة، بما في ذلك round-trip للمفضلة والسجل والتنزيلات الوهمية.
- ترجمة `src/main.cpp` مع mock headers بواسطة g++: نجحت.
- تشغيل UI scripted وإنتاج `frame.png` و`frame_history.png`: نجح.
- سجل الإقلاع المضيف أُنشئ في `build/hostcheck/data/boot.log`.

هذا لا يثبت ABI أو VideoOut أو Pad أو تشغيل PS4.

### 2. OpenOrbis cross compile/link

الأمر الذي نجح:

```sh
export OO_PS4_TOOLCHAIN=/home/ubuntu/toolchains/openorbis/root/OpenOrbis/PS4Toolchain
make build/chlom.elf CC=clang CXX=clang++ LD=ld.lld
```

النتيجة:

- ترجمة C++ لهدف `x86_64-pc-freebsd12-elf`: نجحت.
- ربط `ld.lld` مع `link.x` ومكتبات `lc`, `kernel`, `c++`, `SceLibcInternal`, `ScePad`, `SceUserService`, `SceVideoOut`, `SceSystemService`: نجح.
- `build/chlom.elf`: ELF 64-bit PIE x86-64، كما أظهر `file` و`readelf`.

### 3. FSELF وPKG

في بيئة ARM الحالية، أدوات OpenOrbis Linux الثنائية هي x86-64. المحاولة الأولى فشلت بـ `Exec format error`. ثُبّت qemu-user-static، لكن تشغيل أدوات التغليف تطلب مكتبات amd64 غير متاحة في مستودعات ARM لهذه البيئة (`ports.ubuntu.com` أعاد 404 لحزم amd64). لذلك لم أزعم إنشاء PKG محلياً.

مسار CI يستخدم runner `ubuntu-22.04` x86-64، ويشغّل أدوات OpenOrbis الأصلية مباشرة. أضيفت له assertions تتأكد من وجود ELF وOELF و`eboot.bin` و`param.sfo` وGP4 وPKG، ومن وجود مسارات `eboot.bin` و`param.sfo` و`right.sprx` داخل GP4. يجب تسجيل رقم تشغيل Actions ونتيجة الـ artifact بعد تشغيل workflow فعلياً.

### 4. PS4 فعلي

لم يُختبر على جهاز PS4 فعلي في هذه الجلسة. العناصر التالية ما زالت **غير مثبتة**:

- التثبيت والظهور في القائمة.
- فتح التطبيق واستمرار واجهة VideoOut.
- قراءة DualShock 4 حقيقية.
- Firmware 11.02 وبيئة homebrew المحددة.
- إنشاء `/data/CHLM00001/boot.log` على الجهاز.
- الشبكة وHTTPS ومواقع Google/YouTube.

## الملفات التي تغيّرت

- `Makefile`: مسار OpenOrbis الرسمي، `--paid` المرجعي، هدف ELF صريح، وأدوات `create-gp4` و`PkgTool.Core`.
- `src/chlome_video.h`: تهيئة framebuffer مطابقة للعينة مع 60Hz وتنظيف فشل التخصيص.
- `src/chlome_pad.h`: عدم الإغلاق عند غياب يد التحكم والتحقق من نتيجة القراءة.
- `src/main.cpp`: سجل إقلاع دائم ومراحل تشخيص واضحة.
- `.github/workflows/build.yml`: تحقق أقوى وإزالة اعتماد libssl1.1 التخمني.
- `README-AR.md`: خطوات الهاتف وحدود الاختبار المحدثة.

## المرجع التقني

توثيق OpenOrbis الرسمي يحدد الملفات الأساسية للحزمة (`sce_sys/icon0.png`, `sce_sys/param.sfo`, `eboot.bin`) ويشرح أن الملفات الإضافية المستخدمة من التطبيق يجب تضمينها في الصورة: [Building Homebrew](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain/blob/master/docs/MD/Building%20Homebrew.md). تمت مقارنة Makefile مع [Kravickas/PS4-apps](https://github.com/Kravickas/PS4-apps) وقوالب عينات OpenOrbis المحلية.

## تحقق GitHub Actions الفعلي — run 46893388723

- Commit الذي بُني: `db981df31908c8c6e0a47ac84f86ff6bac0e0326`.
- النتيجة: **success**.
- نجح job `hostcheck` ثم job `build` على `ubuntu-22.04`.
- نجحت خطوات تنزيل OpenOrbis v0.5.4، staging لـ `right.sprx`، cross-build، FSELF، `param.sfo`، GP4، PKG، وفحوصات المسارات.
- Artifact: `CHLOME-PS4-Package`، Artifact ID `15610731825`، الحجم `6745274` بايت.
- PKG الناتج: `IV0000-CHLM00001_00-CHLOMEBROWSER001.pkg`، حجمه `6619136` بايت.
- `eboot.bin` الناتج حجمه `733232` بايت، و`build/chlom.elf` و`build/chlom.oelf` موجودان في artifact.
- GP4 الناتج يحتوي Content ID الصحيح ومسارات `eboot.bin` و`sce_sys/param.sfo` و`sce_sys/icon0.png` و`sce_sys/about/right.sprx`.

هذا النجاح يثبت أن مسار البناء والتغليف على runner x86-64 يعمل. لا يثبت تثبيت PKG أو تشغيله على PS4 فعلي.
