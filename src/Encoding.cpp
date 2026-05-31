#include "Encoding.h"
#include "Protocol.h"

std::vector<char> process_pkt(Message& o) {
    std::vector<char> p;
    p.push_back((char)o.cmd);
    p.insert(p.end(), o.body.begin(), o.body.end());
    return p;
}


std::vector<char> encode_player_input(int row, int col) {
    std::vector<char> out;
    // out.push_back((char)NetCommand::PLAYER_INPUT);
    out.push_back((char)row);
    out.push_back((char)col);
    return out;
}


bool decode_player_input(const std::vector<char>& dat, int& row, int& col) {
    if (dat.empty()) {
        return false;
    }


    row = (int) dat[0];
    col = (int) dat[1];
    std::cout << "\nRow: " << row << '\n';
    std::cout << "Col: " << col << '\n';

    return true;
}

std::vector<char> encode_register(std::string str) {
    return std::vector<char>(str.begin(), str.end());
}

std::vector<char> encode_list_request() {
    // request list of available games/lobbies/rooms
    // for now return an empty vector, no other data 
    // needed to process list request
    return { };
}

std::vector<char> encode_lobby_list(const std::vector<Lobby>& lobbies) {
    // data for current available games/lobbies/rooms
    std::vector<char> out;

    out.push_back((char)lobbies.size());

    for (const Lobby& t_lob : lobbies) {
        out.push_back((char)t_lob.id);
        out.push_back((char)t_lob.player_count);
    }

    return out;
}

std::vector<Lobby> decode_lobby_list(const std::vector<char>& dat) {
    std::vector<Lobby> current;

    // structure
    // | # of lobbies | lobby id | lobby player count | lobby id | ...

    int count = dat[0]; // get number of lobbies
    size_t index = 1;

    for (int i = 0; i < count; i++) {
        Lobby t_lob;
        t_lob.id = dat[index++];
        t_lob.player_count = dat[index++];
        current.push_back(t_lob);
    }

    return current;
}

std::vector<char> encode_create_lobby() {
    // request to create a game/lobby/room
    return { };
}

std::vector<char> encode_lobby_info(const int& id, const PlayerSymbol& p) {
    // Data w/ lobby info
    std::vector<char> t;
    t.push_back((char) id);
    t.push_back((char) p);
    return t;
}

void decode_lobby_info(const std::vector<char>& data, int& id, PlayerSymbol& p) {
    // Decode
    id = data[0];
    p = (PlayerSymbol) data[1];
}


std::vector<char> encode_join(const int & lobby_id) {
    // request to join a game/lobby/room if available
    // ideas?
    return { (char) lobby_id };
}

int decode_join(const std::vector<char>& data) {
    // request to join a game/lobby/room if available
    // ideas?
    return (int) data.back();
}

std::vector<char> encode_start(const Lobby& l) {
    std::vector<char> p;
    GameState st;

    memset(st.board, 0, sizeof(st.board));
    st.turn = l.player1;

    p.resize(sizeof(GameState));
    std::memcpy(p.data(), &st, sizeof(st));

    return p;
    // optional?
    // st.player_x = l.player1
    // st.player_o = l.player2
}

std::vector<char> encode_board(const Lobby& l) {
    std::vector<char> p;
    GameState st;

    memset(st.board, 0, sizeof(st.board));
    st.turn = l.player1;

    p.resize(sizeof(GameState));
    std::memcpy(p.data(), &st, sizeof(st));

    return p;
}

std::vector<char> encode_board(const GameState& st) {
    std::vector<char> p;

    // 1 byte for current player symbol
    p.push_back((char)st.current_player_symbol);

    // 9 bytes for board cells
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            p.push_back(st.board[r][c]);
        }
    }

    return p;
}

void decode_board(const std::vector<char>& p, GameState& out) {
    out.current_player_symbol = (PlayerSymbol)p[0];

    int idx = 1;
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            out.board[r][c] = p[idx++];
        }
    }
}

void decode_board(const std::vector<char>& p, BoardState& b, PlayerSymbol& c) {
    // current game state (board)
    int index = 0;
    c = (PlayerSymbol) p[index++];

    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            b.cells[row][col] = (int) p[index++];
        }
    }

}

std::string decode_register(std::vector<char>& str) {
    return std::string(str.begin(), str.end());
}