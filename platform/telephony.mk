LOCAL_PATH := device/sony/tuba/platform

# Configs
# apns-conf.xml comes from vendor/lineage (full APN list); the device stub had zero APNs,
# which left the modem without an initial attach APN.
PRODUCT_COPY_FILES += \
    $(LOCAL_PATH)/prebuilt/etc/ecc_list.xml:system/etc/ecc_list.xml \
    $(LOCAL_PATH)/prebuilt/etc/spn-conf.xml:system/etc/spn-conf.xml

# Messaging
PRODUCT_PACKAGES += \
    messaging
