// SPDX-License-Identifier: GPL-2.0
/*
 * MPU-6050 I2C IIO driver
 *
 * Copyright (C) 2026 Lee
 */

#include <linux/delay.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/iio/iio.h>
#include <linux/iio/sysfs.h>

#define DEVICE_NAME                     "mpu6050"

/* Register addresses. */
#define MPU6050_REG_SIGNAL_PATH_RESET   0x68
#define MPU6050_REG_PWR_MGMT_1          0x6B
#define MPU6050_REG_WHO_AM_I            0x75
#define MPU6050_REG_SMPLRT_DIV          0x19
#define MPU6050_REG_ACCEL_CONFIG        0x1C
#define MPU6050_REG_CONFIG              0x1A
#define MPU6050_REG_ACCEL_XOUT_H        0x3B

/* Initialization value. */
#define MPU6050_WHO_AM_I_EXPECTED       0x68
#define MPU6050_DEVICE_RESET            0x80
#define MPU6050_SIG_PATH_RESET_ALL      0x07
#define MPU6050_ACCEL_FS_4G             0x08
#define MPU6050_CONFIG_DLPF_94HZ       0x02
#define MPU6050_SMPLRT_DIV_125HZ       0x07

struct mpu6050_data {
        struct i2c_client *client;
};

static int mpu6050_read_reg(struct i2c_client *client, u8 reg, u8 *val)
{
        int ret;

        ret = i2c_smbus_read_byte_data(client, reg);
        if (ret < 0)
                return ret;

        *val = (u8)ret;
        return 0;
}

static int mpu6050_write_reg(struct i2c_client *client, u8 reg, u8 val)
{
        return i2c_smbus_write_byte_data(client, reg, val);
}

/*
 * Read all 6 bytes of accel data and return the requested axis
 */
static int mpu6050_read_raw(struct iio_dev *indio_dev,
                            const struct iio_chan_spec *chan,
                            int *val, int *val2, long mask)
{
        struct mpu6050_data *data = iio_priv(indio_dev);
        u8 reg = MPU6050_REG_ACCEL_XOUT_H;
        u8 rx_buf[6] = { 0 };
        struct i2c_msg msgs[2];
        int index;
        int ret;

        if (mask != IIO_CHAN_INFO_RAW)
                return -EINVAL;

        switch (chan->channel2) {
        case IIO_MOD_X:
                index = 0;
                break;
        case IIO_MOD_Y:
                index = 2;
                break;
        case IIO_MOD_Z:
                index = 4;
                break;
        default:
                return -EINVAL;
        }

        msgs[0].addr = data->client->addr;
        msgs[0].flags = 0;
        msgs[0].len = 1;
        msgs[0].buf = &reg;

        msgs[1].addr = data->client->addr;
        msgs[1].flags = I2C_M_RD;
        msgs[1].len = sizeof(rx_buf);
        msgs[1].buf = rx_buf;

        ret = i2c_transfer(data->client->adapter, msgs, 2);
        if (ret != 2) {
                dev_err(&data->client->dev,
                        "i2c_transfer failed (ret=%d)\n", ret);
                return -EIO;
        }

        *val = (s16)((rx_buf[index] << 8) | rx_buf[index + 1]);
        return IIO_VAL_INT;
}

/*
 * Set accelerometer full-scale range (0 = 2g, 1 = 4g, 2 = 8g, 3 = 16g)
 */
static ssize_t mpu6050_store_accel_range(struct device *dev,
                                        struct device_attribute *attr,
                                        const char *buf, size_t len)
{
        struct mpu6050_data *data = iio_priv(dev_to_iio_dev(dev));
        int val;
        int ret;

        ret = kstrtoint(buf, 0, &val);
        if (ret)
                return ret;
        if (val < 0 || val > 3)
                return -EINVAL;

        ret = mpu6050_write_reg(data->client, MPU6050_REG_ACCEL_CONFIG,
                                (u8)(val << 3));
        if (ret < 0)
                return ret;

        return len;
}

/* Set Digital Low Pass Filter(DLPF) configuration (0 - 7) */
static ssize_t mpu6050_store_dlpf(struct device *dev,
                                 struct device_attribute *attr,
                                 const char *buf, size_t len)
{
        struct mpu6050_data *data = iio_priv(dev_to_iio_dev(dev));
        int val;
        int ret;

        ret = kstrtoint(buf, 0, &val);
        if (ret)
                return ret;
        if (val < 0 || val > 7)
                return -EINVAL;

        ret = mpu6050_write_reg(data->client, MPU6050_REG_CONFIG, (u8)val);
        if (ret < 0)
                return ret;

        return len;
}

/* Set sample rate divider (0 - 255) */
static ssize_t mpu6050_store_smplrt_div(struct device *dev,
                                        struct device_attribute *attr,
                                        const char *buf, size_t len)
{
        struct mpu6050_data *data = iio_priv(dev_to_iio_dev(dev));
        int val;
        int ret;

        ret = kstrtoint(buf, 0, &val);
        if (ret)
                return ret;
        if (val < 0 || val > 255)
                return -EINVAL;

        ret = mpu6050_write_reg(data->client, MPU6050_REG_SMPLRT_DIV,
                                (u8)val);
        if (ret < 0)
                return ret;

        return len;
}

/* Sysfs attributes for configurating sensor parameters. */
static IIO_DEVICE_ATTR(accel_range, 0200, NULL, mpu6050_store_accel_range, 0);
static IIO_DEVICE_ATTR(dlpf, 0200, NULL, mpu6050_store_dlpf, 0);
static IIO_DEVICE_ATTR(smplrt_div, 0200, NULL, mpu6050_store_smplrt_div, 0);

static struct attribute *mpu6050_attributes[] = {
        &iio_dev_attr_accel_range.dev_attr.attr,
        &iio_dev_attr_dlpf.dev_attr.attr,
        &iio_dev_attr_smplrt_div.dev_attr.attr,
        NULL,
};

static const struct attribute_group mpu6050_attribute_group = {
        .attrs = mpu6050_attributes,
};

static const struct iio_info mpu6050_info = {
        .read_raw = mpu6050_read_raw,
        .attrs = &mpu6050_attribute_group,
};

#define MPU6050_ACCEL_CHANNEL(axis) {                  \
        .type = IIO_ACCEL,                             \
        .modified = 1,                                 \
        .channel2 = IIO_MOD_##axis,                    \
        .info_mask_separate = BIT(IIO_CHAN_INFO_RAW),  \
        .scan_index = -1,                              \
}

static const struct iio_chan_spec mpu6050_channels[] = {
        MPU6050_ACCEL_CHANNEL(X),
        MPU6050_ACCEL_CHANNEL(Y),
        MPU6050_ACCEL_CHANNEL(Z),
};

static int mpu6050_probe(struct i2c_client *client)
{
        struct iio_dev *indio_dev;
        struct mpu6050_data *data;
        u8 who_am_i;
        int ret;

        /* Device identification. */
        ret = mpu6050_read_reg(client, MPU6050_REG_WHO_AM_I, &who_am_i);
        if (ret < 0) {
                dev_err(&client->dev, "Failed to read WHO_AM_I register\n");
                return ret;
        }
        if (who_am_i != MPU6050_WHO_AM_I_EXPECTED) {
                dev_err(&client->dev,
                        "Device not recognized. WHO_AM_I = 0x%02x (expected 0x%02x)\n",
                        who_am_i, MPU6050_WHO_AM_I_EXPECTED);
                return -ENODEV;
        }

        /* Reset, delays, and wake-up sequence. */
        ret = mpu6050_write_reg(client, MPU6050_REG_PWR_MGMT_1,
                                MPU6050_DEVICE_RESET);
        if (ret < 0)
                return ret;
        msleep(100);

        ret = mpu6050_write_reg(client, MPU6050_REG_SIGNAL_PATH_RESET,
                                MPU6050_SIG_PATH_RESET_ALL);
        if (ret < 0)
                return ret;
        msleep(100);

        ret = mpu6050_write_reg(client, MPU6050_REG_PWR_MGMT_1, 0x01);
        if (ret < 0)
                return ret;
        msleep(100);

        /* Accelerometer configuration. */
        ret = mpu6050_write_reg(client, MPU6050_REG_ACCEL_CONFIG,
                                MPU6050_ACCEL_FS_4G);
        if (ret < 0)
                return ret;

        ret = mpu6050_write_reg(client, MPU6050_REG_CONFIG,
                                MPU6050_CONFIG_DLPF_94HZ);
        if (ret < 0)
                return ret;

        ret = mpu6050_write_reg(client, MPU6050_REG_SMPLRT_DIV,
                                MPU6050_SMPLRT_DIV_125HZ);
        if (ret < 0)
                return ret;

        /* Allocate and register IIO device */
        indio_dev = devm_iio_device_alloc(&client->dev, sizeof(*data));
        if (!indio_dev)
                return -ENOMEM;

        data = iio_priv(indio_dev);
        data->client = client;

        indio_dev->name = DEVICE_NAME;
        indio_dev->info = &mpu6050_info;
        indio_dev->modes = INDIO_DIRECT_MODE;
        indio_dev->channels = mpu6050_channels;
        indio_dev->num_channels = ARRAY_SIZE(mpu6050_channels);

        ret = devm_iio_device_register(&client->dev, indio_dev);
        if (ret < 0)
                return ret;

        dev_info(&client->dev, "MPU-6050 initialized as IIO device\n");
        return 0;
}

static const struct of_device_id mpu6050_of_match[] = {
        { .compatible = "invensense,mpu6050" },
        { }
};
MODULE_DEVICE_TABLE(of, mpu6050_of_match);

static const struct i2c_device_id mpu6050_id[] = {
        { "mpu6050", 0 },
        { }
};
MODULE_DEVICE_TABLE(i2c, mpu6050_id);

static struct i2c_driver mpu6050_i2c_driver = {
        .driver = {
                .name = DEVICE_NAME,
                .of_match_table = mpu6050_of_match,
        },
        .probe = mpu6050_probe,
        .id_table = mpu6050_id,
};
module_i2c_driver(mpu6050_i2c_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Lee");
MODULE_DESCRIPTION("MPU-6050 IIO accelerometer driver");

