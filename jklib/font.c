/*
	Copyright (c) 2026 NorthernSturgeon
	SPDX-License-Identifier: MPL-2.0

	This Source Code Form is subject to the terms of the Mozilla Public 
	License, v. 2.0. If a copy of the MPL was not distributed with this
	file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#include "jklib/font_table.h"

uint8_t* get_symbol_by_id(uint8_t sym_id){
	for (size_t i = 0; i < font_offset_table_size; i++){
		if ((sym_id >= font_offset_table[i][0]) && (sym_id <= font_offset_table[i][1]))
			return (uint8_t*)font_symbol_table[sym_id-font_offset_table[i][2]];
	}
	return (uint8_t*)&undefined;
}