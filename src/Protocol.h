#ifndef PROTOCOL_H
#define PROTOCOL_H
#include <string>
#include <cstdint>
#include <vector>

enum class NetCommand : uint8_t {
    // Client to server
    REGISTER      = 0x01,
    LIST_GAMES    = 0x02,
    CREATE_GAME   = 0x03,
    JOIN_GAME     = 0x04,
    EXIT_GAME     = 0x05,
    PLAYER_INPUT  = 0x06,

    // Server to client
    REGISTER_OK   = 0x10,
    REGISTER_FAIL = 0x11,

    GAME_LIST     = 0x12,
    GAME_CREATED  = 0x13,
    JOIN_OK       = 0x14,
    JOIN_FAIL     = 0x15,
    EXIT_OK       = 0x16, 
    START_GAME    = 0x17,

    GAME_UPDATE   = 0x20, // primary gameplay update

    // Error, close
    ERROR_MSG     = 0x30,
    SERVER_SHUTDOWN = 0x31,
    NONE = 0x32
};

// To signify what symbol a client is (either X or O)
enum class PlayerSymbol { NONE=0, X=1, O=2 };

struct Message {
    NetCommand cmd;
    int connection_id;
    std::vector<char> body;
};

struct GameState {
    int board[3][3] = {0};
    int turn; // player1 (X) = 1, player2 (0) = 2
    int current_player_turn;
    PlayerSymbol current_player_symbol; 
};


struct Lobby {
    int id; // lobby id
    uint8_t player_count; // 1 or 2
    int player1; // id of player1, -1 indicates no player
    int player2;
    int player_turn;

    GameState game;
};

struct BoardState {
    // 3 rows, 3 columns, 9 tiles
    // 0 signifies empty, 1 for X, 2 for O
    int cells[3][3] = {0};
    PlayerSymbol current_player_turn;
};

enum class EventType {
    None,
    LobbyList,       // got a list of lobbies
    GameCreated,     // created a game
    JoinAccepted,    // join OK
    GameStart,       // game is starting
    GameUpdate,      // board changed
    ErrorMessage     // server error
};

struct GameEvent {
    EventType type = EventType::None;

    int connection_id = -1;  // unused for client

    std::vector<Lobby> lobby_list;

    struct {
        int lobby_id;
        PlayerSymbol mySymbol;
    } join;

    struct {
        BoardState board;
        PlayerSymbol currentTurn;
    } start;

    struct {
        BoardState board;
        PlayerSymbol currentTurn;
    } update;

    std::string error_msg;
};

enum class ServerEventType {
    Register,
    ListGames,
    CreateGame,
    JoinGame,
    PlayerMove,
    ExitGame,
    Unregister,
    Invalid
};

struct ServerEvent {
    ServerEventType type;

    int connection_id;
    int lobby_id;
    int row;
    int col;
    std::string username;
};


struct UIEvent {
    enum class Type {
        NONE,
        JOIN,
        CREATE,
        LIST,
        MOVE
    } action;

    int lobby_id = -1;   // for join
    int row = -1;        // for moves
    int col = -1;
};

#endif