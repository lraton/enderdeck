Import("env")
import os

platform = env.PioPlatform()
framework_dir = platform.get_package_dir("framework-stm32cubef2")
freertos_dir = os.path.join(framework_dir, "Middlewares", "Third_Party", "FreeRTOS", "Source")

env.Append(
    CPPPATH=[
        os.path.join(freertos_dir, "include"),
        os.path.join(freertos_dir, "portable", "GCC", "ARM_CM3"),
    ]
)

freertos_filter = [
    "+<tasks.c>",
    "+<queue.c>",
    "+<list.c>",
    "+<timers.c>",
    "+<event_groups.c>",
    "+<portable/GCC/ARM_CM3/port.c>",
    "+<portable/MemMang/heap_4.c>",
]

env.BuildSources(
    os.path.join("$BUILD_DIR", "FreeRTOS"),
    freertos_dir,
    src_filter=freertos_filter,
)
