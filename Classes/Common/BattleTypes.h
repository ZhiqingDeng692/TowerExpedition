
#pragma once

#include <string>
#include <cstdint>

// ==================== ID 类型 ====================

// 玩家 ID
using PlayerId = std::string;

// 角色类型 ID
using CharacterId = std::string;

// 卡牌类型 ID
using CardId = std::string;

// 卡牌实例 ID
using CardInstanceId = uint64_t;

// 敌人实例 ID
using EnemyId = std::string;

// 敌人类型 ID
using EnemyTypeId = std::string;

// 遗物 ID
using RelicId = std::string;


// ==================== 战斗阶段 ====================

enum class BattlePhase
{
    NotStarted,     // 尚未开始
    PlayerTurn,     // 玩家回合
    EnemyTurn,      // 敌人回合
    Finished        // 战斗结束
};


// ==================== 战斗结果 ====================

enum class BattleResultType
{
    None,           // 尚无结果
    Victory,        // 玩家胜利
    Defeat          // 玩家失败
};


// ==================== 目标类型 ====================

enum class TargetType
{
    None,           // 无目标
    Player,         // 玩家
    Enemy           // 敌人
};


// ==================== 目标引用类 ====================

class TargetRef
{
private:
    TargetType type;
    std::string id;

public:
    // 构造函数
    TargetRef(
        TargetType type = TargetType::None,
        const std::string& id = ""
    )
		: type(type), id(id) //成员初始化列表
    {
    }

	// 获取目标类型 供外部使用
    TargetType getType() const
    {
        return type;
    }

    // 获取目标 ID
    const std::string& getId() const
    {
        return id;
    }

    // 判断是否存在有效目标
    bool hasTarget() const
    {
        return type != TargetType::None && !id.empty();
    }
};
