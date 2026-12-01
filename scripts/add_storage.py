Import("env")
import os

platform = env.PioPlatform()
framework_dir = platform.get_package_dir("framework-stm32cubef2")

fatfs_dir = os.path.join(framework_dir, "Middlewares", "Third_Party", "FatFs", "src")
usbh_core = os.path.join(framework_dir, "Middlewares", "ST", "STM32_USB_Host_Library", "Core")
usbh_msc  = os.path.join(framework_dir, "Middlewares", "ST", "STM32_USB_Host_Library", "Class", "MSC")

env.Append(
    CPPPATH=[
        fatfs_dir,
        os.path.join(usbh_core, "Inc"),
        os.path.join(usbh_msc, "Inc"),
    ]
)

env.BuildSources(
    os.path.join("$BUILD_DIR", "FatFs"),
    fatfs_dir,
    src_filter=["+<ff.c>", "+<ff_gen_drv.c>", "+<diskio.c>"],
)

env.BuildSources(
    os.path.join("$BUILD_DIR", "USBH_Core"),
    os.path.join(usbh_core, "Src"),
    src_filter=["+<usbh_core.c>", "+<usbh_ctlreq.c>", "+<usbh_ioreq.c>", "+<usbh_pipes.c>"],
)

env.BuildSources(
    os.path.join("$BUILD_DIR", "USBH_MSC"),
    os.path.join(usbh_msc, "Src"),
    src_filter=["+<usbh_msc.c>", "+<usbh_msc_bot.c>", "+<usbh_msc_scsi.c>"],
)
