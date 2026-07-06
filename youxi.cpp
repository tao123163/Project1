#include <iostream>
#include <vector>
#include <limits>


// ============================================================================
// 1. MODEL (模型层): 负责核心游戏数据结构与业务逻辑，完全隔离任何终端输入输出(std::cout/cin)
// ============================================================================
class GameModel {
private:
    char board[3][3];  // 3x3 棋盘，存储 ' ', 'X', 'O'
    char currentTurn;  // 当前执子方：'X' 代表玩家1/人类玩家，'O' 代表玩家2/AI
    int gameMode;      // 游戏模式：1 为双人对战 (PVP)，2 为人机对战 (PVE)

public:
    GameModel() {
        resetGame(1);
    }

    // 初始化/重置棋盘状态
    void resetGame(int mode) {
        gameMode = mode;
        currentTurn = 'X'; // 默认 'X' 先手
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                board[i][j] = ' ';
            }
        }
    }

    // 获取棋盘只读指针，供 View 渲染使用
    const char (*getBoard() const)[3] {
        return board;
    }

    char getCurrentTurn() const {
        return currentTurn;
    }

    int getGameMode() const {
        return gameMode;
    }

    // 核心逻辑：玩家尝试落子
    bool makeMove(int row, int col) {
        // 边界检查与占用检查
        if (row < 0 || row >= 3 || col < 0 || col >= 3 || board[row][col] != ' ') {
            return false;
        }
        board[row][col] = currentTurn;
        switchTurn(); // 落子成功后切换回合
        return true;
    }

    // 扩展功能：AI落子策略（自动选择第一个发现的空档落子）
    void makeAIMove() {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (board[i][j] == ' ') {
                    board[i][j] = currentTurn;
                    switchTurn();
                    return;
                }
            }
        }
    }

    // 切换当前玩家
    void switchTurn() {
        currentTurn = (currentTurn == 'X') ? 'O' : 'X';
    }

    // 平局判定：棋盘是否被填满
    bool isBoardFull() const {
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (board[i][j] == ' ') return false;
            }
        }
        return true;
    }

    // 胜负判定算法
    // 返回 'X' 或 'O' 代表对应的获胜方；返回 ' ' 代表目前无人获胜
    char checkWin() const {
        // 1. 检查所有行与列
        for (int i = 0; i < 3; ++i) {
            if (board[i][0] != ' ' && board[i][0] == board[i][1] && board[i][1] == board[i][2])
                return board[i][0];
            if (board[0][i] != ' ' && board[0][i] == board[1][i] && board[1][i] == board[2][i])
                return board[0][i];
        }
        // 2. 检查主对角线与副对角线
        if (board[0][0] != ' ' && board[0][0] == board[1][1] && board[1][1] == board[2][2])
            return board[0][0];
        if (board[0][2] != ' ' && board[0][2] == board[1][1] && board[1][1] == board[2][0])
            return board[0][2];

        return ' '; // 暂无获胜者
    }
};

// ============================================================================
// 2. VIEW (视图层): 纯界面展现层，无状态，仅通过参数接收数据并负责终端打印
// ============================================================================
class GameView {
public:
    void displayWelcome() {
        std::cout << "=========================================\n";
        std::cout << "   欢迎来到基于 MVC 架构的井字棋游戏\n";
        std::cout << "=========================================\n";
    }

    // 提示输入模式，并对非法控制台输入做防御
    int promptGameMode() {
        int mode;
        std::cout << "请选择游戏模式:\n";
        std::cout << "1. 双人对战 (PVP)\n";
        std::cout << "2. 人机对战 (PVE)\n";
        std::cout << "请输入序列号 (1 或 2): ";
        while (!(std::cin >> mode) || (mode != 1 && mode != 2)) {
            std::cout << "输入错误！请输入数字 1 或 2: ";
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }
        return mode;
    }

    // 渲染 3x3 棋盘界面
    void displayBoard(const char board[3][3]) {
        std::cout << "\n  当前棋盘状态:\n";
        std::cout << "    0   1   2 \n";
        std::cout << "  +---+---+---+\n";
        for (int i = 0; i < 3; ++i) {
            std::cout << i << " | " << board[i][0] << " | " << board[i][1] << " | " << board[i][2] << " |\n";
            std::cout << "  +---+---+---+\n";
        }
        std::cout << std::endl;
    }

    void displayTurnPrompt(char player, int mode) {
        if (mode == 2 && player == 'O') {
            std::cout << "【AI】正在思考落子位置...\n";
        }
        else {
            std::cout << "轮到玩家 【" << player << "】 行动。请输入行号和列号 (空格隔开，如 0 2): ";
        }
    }

    void displayInvalidMove() {
        std::cout << "【错误】输入的位置不合法或该位置已被占用，请重新输入！\n";
    }

    void displayResult(char winner) {
        std::cout << "=========================================\n";
        if (winner == 'D') {
            std::cout << "         游戏结束！棋盘已满，平局！\n";
        }
        else {
            std::cout << "     恭喜！最终的获胜者是玩家 【" << winner << "】！\n";
        }
        std::cout << "=========================================\n";
    }
};

// ============================================================================
// 3. CONTROLLER (控制层): 系统核心驱动中枢，负责游戏生命周期和事件分发
// ============================================================================
class GameController {
private:
    GameModel model;
    GameView view;

    // 处理人类玩家的回合输入
    void handlePlayerTurn() {
        int row, col;
        view.displayTurnPrompt(model.getCurrentTurn(), model.getGameMode());
        while (true) {
            if (std::cin >> row >> col) {
                // 如果落子成功，跳出循环
                if (model.makeMove(row, col)) {
                    break;
                }
            }
            else {
                // 清理非法字符输入缓存（如用户误输了字母）
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            }
            view.displayInvalidMove();
            view.displayTurnPrompt(model.getCurrentTurn(), model.getGameMode());
        }
    }

public:
    // 启动游戏主循环 (Game Loop)
    void runGame() {
        view.displayWelcome();
        int mode = view.promptGameMode();
        model.resetGame(mode);

        char winner = ' ';
        while (true) {
            // 1. 刷新绘制当前棋盘
            view.displayBoard(model.getBoard());

            // 2. 根据当前回合和模式，决定是玩家下棋还是AI下棋
            if (model.getGameMode() == 2 && model.getCurrentTurn() == 'O') {
                view.displayTurnPrompt('O', 2);
                model.makeAIMove();
            }
            else {
                handlePlayerTurn();
            }

            // 3. 检查状态：是否有人获胜
            winner = model.checkWin();
            if (winner != ' ') {
                break;
            }

            // 4. 检查状态：是否全满平局
            if (model.isBoardFull()) {
                winner = 'D'; // 'D' 代表 Draw（平局）
                break;
            }
        }

        // 游戏结束，打印最终棋盘战报
        view.displayBoard(model.getBoard());
        view.displayResult(winner);
    }
};

// ============================================================================
// 4. 程序入口
// ============================================================================
int main() {
    // 设置支持本地中文控制台显示（防止 Visual Studio 终端乱码）
    std::setlocale(LC_ALL, "zh_CN.UTF-8");

    GameController game;
    game.runGame();

    return 0;
}
