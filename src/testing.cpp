#include "Encoding.h"

int main() {
    // test encoders/decoders here

    // encode/decode player input
    int row = 1;
    int col = 2;
    // std::vector<char> encode_player_input(int row, int col)
    std::vector<char> t1 = encode_player_input(row, col);

    decode_player_input(t1);
}