#pragma once

#include <iosfwd>
#include <string>
#include <sstream>

#include "board.h"
#include "transposition_table.h"

class UCI {
public:
    UCI(std::istream& in, std::ostream& out);

    void loop();

    bool handle(const std::string& line);

    const Board& board() const {
        return board_;
    }

private:
    std::istream& in_;
    std::ostream& out_;

    Board board_;
    TranspositionTable tt_{16};

    void cmd_position(std::istringstream& is);
   
    bool apply_move_string(
        Board& b,
        const std::string& s
    );
    void cmd_go(std::istringstream& is);
};