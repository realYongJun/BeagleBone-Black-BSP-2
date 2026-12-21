IMAGE_BOOT_FILES:append = " uImage args"

do_image_wic[depends] += "falcon-args:do_deploy"
