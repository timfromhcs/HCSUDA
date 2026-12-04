import sys
import zipfile

source, target = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(source, "r") as src, zipfile.ZipFile(target, "w") as dst:
    for item in src.infolist():
        name = item.filename.replace("\\", "/")
        stored = name == "resources.arsc" or name.startswith("lib/")
        method = zipfile.ZIP_STORED if stored else zipfile.ZIP_DEFLATED
        info = zipfile.ZipInfo(name, date_time=item.date_time)
        info.compress_type = method
        info.external_attr = item.external_attr
        dst.writestr(info, src.read(item.filename))
print("APK_ZIP_NORMALIZED", target)
