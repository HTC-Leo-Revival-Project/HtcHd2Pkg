#include <Chipset/i2c.h>
#include <Library/I2CLib.h>
#include <Library/Pcom.h>

#include <Chipset/clock.h>
#include <Chipset/iomap.h>
#include <Chipset/irqs.h>
#include <Chipset/gpio.h>

#define GPIO_I2C_CLK 95
#define GPIO_I2C_DAT 96

static void msm_set_i2c_mux(int mux_to_i2c) {
	if (mux_to_i2c) {
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_CLK, 0, MSM_GPIO_CFG_OUTPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_8MA), 0);
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_DAT, 0, MSM_GPIO_CFG_OUTPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_8MA), 0);
	} else {
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_CLK, 1, MSM_GPIO_CFG_INPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_2MA), 0);
		pcom_gpio_tlmm_config(MSM_GPIO_CFG(GPIO_I2C_DAT, 1, MSM_GPIO_CFG_INPUT, MSM_GPIO_CFG_NO_PULL, MSM_GPIO_CFG_2MA), 0);
	}
}

VOID
GetI2CData (
    struct msm_i2c_pdata *i2c_data
)
{
   // Return data
   i2c_data->i2c_clock = 400000;
   i2c_data->clk_nr	= I2C_CLK;
   i2c_data->irq_nr = INT_PWB_I2C;
   i2c_data->scl_gpio = GPIO_I2C_CLK;
   i2c_data->sda_gpio = GPIO_I2C_DAT;
   i2c_data->set_mux_to_i2c = &msm_set_i2c_mux;
   i2c_data->i2c_base = MSM_I2C_BASE;
}