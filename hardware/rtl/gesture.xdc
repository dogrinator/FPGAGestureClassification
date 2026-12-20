create_pblock pblock_CNN_0
add_cells_to_pblock [get_pblocks pblock_CNN_0] [get_cells -quiet [list main_i/CNN_0]]
resize_pblock [get_pblocks pblock_CNN_0] -add {SLICE_X40Y0:SLICE_X99Y149 \
                                               DSP48_X2Y0:DSP48_X3Y59 \
                                               RAMB18_X2Y0:RAMB18_X4Y59 \
                                               RAMB36_X2Y0:RAMB36_X4Y29 \
}
set_property RESET_AFTER_RECONFIG true [get_pblocks pblock_CNN_0]
set_property SNAPPING_MODE ROUTING [get_pblocks pblock_CNN_0]

set_property -dict {PACKAGE_PIN W14 IOSTANDARD LVCMOS33} [get_ports CS]
set_property -dict {PACKAGE_PIN Y14 IOSTANDARD LVCMOS33} [get_ports MISO]
set_property -dict {PACKAGE_PIN T11 IOSTANDARD LVCMOS33} [get_ports MOSI]
set_property -dict {PACKAGE_PIN T10 IOSTANDARD LVCMOS33} [get_ports SCLK]
