# SPDX-License-Identifier: GPL-2.0
dtb-y += exynos/exynos5433-tm2e.dtb
dtbo-y += exynos/exynos9830-universal9830_r06.dtbo
dtbo-y += exynos/exynos9830-smdk9830_r02.dtbo
dtb-y += exynos/exynos7-espresso.dtb
dtb-y += exynos/exynos5433-tm2.dtb
dtbo-y += exynos/exynos9830-universal9830_r05.dtbo
dtb-y += exynos/exynos9830.dtb
dtbo-y += exynos/exynos9830-universal9830_r10.dtbo
dtbo-y += exynos/exynos9830-universal9830_r04.dtbo
# HyOS990: árvore unificada S20+ 5G (y2s, SM-G986B) e S20+ LTE (y2slte, SM-G985F).
# O modelo vem de HYOS_DEVICE (padrão: y2s); cada build gera o dtbo de um só modelo.
HYOS_DEVICE ?= y2s
ifeq ($(HYOS_DEVICE),y2slte)
dtbo-y += samsung/exynos990-y2slte_eur_open_21.dtbo
dtbo-y += samsung/exynos990-y2slte_eur_open_00.dtbo
else
dtbo-y += samsung/exynos990-y2s_eur_open_06.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_17.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_04.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_19.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_05.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_16.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_21.dtbo
dtbo-y += samsung/exynos990-y2s_eur_open_18.dtbo
endif

targets += dtbs
DTB_LIST  := $(dtb-y) $(dtbo-y)
always    := $(DTB_LIST)

dtbs: $(addprefix $(obj)/, $(DTB_LIST))

clean-files := *.dtb*
