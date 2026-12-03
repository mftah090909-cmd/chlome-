

## تحديث 2026-12-03 — الأيقونة ومحاولة PKG

- تم إنشاء هوية CHLOME رسومية جديدة أصلية بألوان كحلية وسماوية وذهبية، وإدراجها في `browser-engine/app/sce_sys/icon0.png` ونسخة المشروع الأساسية `sce_sys/icon0.png`، مع حفظ المصدرين في `branding/`.
- تم إصلاح `browser-engine/app/build.sh` ليقرأ `env.sh` من checkout الحالي عبر `$WISP` بدلاً من المسار القديم `/home/ubuntu/wisp`.
- تمت محاولة `./browser-engine/build-chlome.sh package` فعلياً. توقفت قبل الترجمة لأن `/home/ubuntu/ps4-kit/toolchain/env.sh` غير موجود في البيئة الحالية. لم ينتج عن المحاولة أي PKG، ولم يتم اعتبار حزمة OrbisWeb الأصلية حزمة CHLOME.
- نتيجة تشغيل CHLOME على PS4 ما زالت غير قابلة للتحقق من هذه البيئة؛ يلزم توفير OpenOrbis/ps4-kit والاعتماديات ثم تشغيل الحزمة على جهاز PS4 متوافق فعلياً.
