/* Hypcade: Copyright (C) 2026 Francesco Orabona. */
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <cstring>

// VP380 character display. Keep the whole page: score/service/high-score text
// is not restricted to the third line used by DL2's gameplay prompts.
struct PhilipsText {
    static constexpr unsigned rows = 24, columns = 40;
    char page[rows][columns + 1] = {};
    bool visible = true;

    template<class Emit>
    bool apply(const unsigned char *command, size_t size, Emit emit,
               const char *replacement = nullptr) {
        if (!command || size < 4 || std::memcmp(command, "D/", 2)) return false;
        if (size == 5 && !std::memcmp(command, "D/HCL", 5)) {
            std::memset(page, 0, sizeof(page));
            for (unsigned row = 0; row < rows; ++row) emit(row, "");
        } else if (size == 4 && command[2] == 'E' && (command[3] == '0' || command[3] == '1')) {
            visible = command[3] == '1';
            for (unsigned row = 0; row < rows; ++row) emit(row, visible ? page[row] : "");
        } else {
            if (size < 9 || command[2] != 'W' || command[7] != '@' || command[size-1] != '@') return false;
            for (unsigned i = 3; i < 7; ++i) if (command[i] < '0' || command[i] > '9') return false;
            unsigned row = 10 * (command[3]-'0') + command[4]-'0';
            unsigned column = 10 * (command[5]-'0') + command[6]-'0';
            const size_t length = size - 9;
            if (row >= rows || column >= columns || length > columns-column) return false;
            for (size_t i = 0; i < length; ++i)
                if ((command[8+i] < 32 && command[8+i] != 0x13) || command[8+i] > 126) return false;
            // ROM writes replace cells, including spaces; other columns survive.
            for (unsigned i = 0; i < columns; ++i) if (!page[row][i]) page[row][i] = ' ';
            const size_t replaced = replacement ? std::strlen(replacement) : 0;
            for (size_t i = 0; i < length; ++i)
                page[row][column+i] = replacement ? (i < replaced ? replacement[i] : ' ') : command[8+i];
            emit(row, visible ? page[row] : "");
        }
        return true;
    }
};
