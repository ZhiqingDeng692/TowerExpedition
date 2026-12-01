
#pragma once

#include <string>


// ==================== 操作错误类型 ====================

enum class ActionError
{
    None,               // 没有错误

    InvalidPlayer,      // 玩家不存在
    NotYourTurn,        // 不是当前玩家的回合

    CardNotFound,       // 卡牌不存在
    CardNotInHand,      // 卡牌不在手牌中

    NotEnoughEnergy,    // 能量不足

    InvalidTarget,      // 目标无效

    BattleNotStarted,   // 战斗尚未开始
    BattleFinished      // 战斗已经结束
};


// ==================== 操作结果类 ====================

class ActionResult
{
private:
    bool success;

    ActionError error;

    std::string message;

    // 私有构造函数
    ActionResult(
        bool success,
        ActionError error,
        const std::string& message
    )
        : success(success),
        error(error),
        message(message)
    {
    }

public:

    // 创建成功结果
    static ActionResult Success(
        const std::string& message = "Operation successful."
    )
    {
        return ActionResult(
            true,
            ActionError::None,
            message
        );
    }

    // 创建失败结果
    static ActionResult Failure(
        ActionError error,
        const std::string& message
    )
    {
        return ActionResult(
            false,
            error,
            message
        );
    }

    // 判断操作是否成功
    bool isSuccess() const
    {
        return success;
    }

    // 获取错误类型
    ActionError getError() const
    {
        return error;
    }

    // 获取操作反馈信息
    const std::string& getMessage() const
    {
        return message;
    }
};
