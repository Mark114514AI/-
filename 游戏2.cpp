#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// 全局常量定义
#define MAX_HP 100
#define MAX_INVENTORY 5
#define MAX_BUFF 3
#define MAX_TEAM 4

// 道具类型枚举（修正：与BuffType区分开）
typedef enum {
    ITEM_NONE,
    FIRST_AID_KIT, // 急救包
    AMMO,          // 弹药
    RARE_WEAPON    // 稀有武器
} ItemType;

// Buff类型枚举
typedef enum {
    BUFF_NONE,
    HUNGER,       // 饥饿Buff（吸血）
    INTELLECT,    // 智力Buff（技能伤害提升）
    DEFENSE,      // 防御Buff（减伤）
    HIDE,         // 隐匿Buff（不遇怪）
    EARTH,        // 大地Buff（防御大幅提升）
    DRAGON        // 龙神之力（伤害翻倍）
} BuffType;

// 队友类型枚举
typedef enum {
    MAIN_CHAR,    // 男主
    FEMALE_CLASSMATE, // 同班女生（远程）
    MALE_FRIEND,  // 死党（坦克）
    FEMALE_NEIGHBOR  // 邻居女生（辅助）
} TeamMemberType;

// Buff结构体
typedef struct {
    BuffType type;
    int duration; // 持续回合数
    int effect;   // 效果值（如吸血比例、防御提升值）
} Buff;

// 道具结构体
typedef struct {
    ItemType type;
    int count; // 数量
} Item;

// 队友结构体
typedef struct {
    TeamMemberType type;
    char name[20];
    int hp;
    int max_hp;
    int atk;
    int skill_cd; // 技能冷却回合
} TeamMember;

// 敌人结构体
typedef struct {
    char name[30];
    int hp;
    int atk;
    int is_elite; // 是否为精英怪（1=是，0=否）
} Enemy;

// 场景结构体
typedef struct {
    int main_scene; // 主场景（1-7）
    int sub_scene;  // 小关（1-3）
    char name[50];  // 场景名称
    char debuff[50]; // 场景Debuff（无则为空）
    Enemy normal_enemies[3]; // 小怪列表
    Enemy elite_enemy;       // 精英怪
    int enemy_count;         // 小怪数量
    int has_elite;           // 是否有精英怪（1=是，0=否）
} Scene;

// 全局变量
TeamMember team[MAX_TEAM];
int team_count = 1; // 初始仅男主
Item inventory[MAX_INVENTORY];
Buff buffs[MAX_BUFF];
int buff_count = 0;
Scene current_scene;
int game_over = 0;

// 初始化游戏数据
void init_game() {
    // 初始化男主
    team[0].type = MAIN_CHAR;
    strcpy(team[0].name, "男主");
    team[0].hp = MAX_HP;
    team[0].max_hp = MAX_HP;
    team[0].atk = 20;
    team[0].skill_cd = 0;

    // 初始化道具（修正：ItemType与BuffType区分）
    inventory[0].type = FIRST_AID_KIT;
    inventory[0].count = 3;
    inventory[1].type = AMMO;
    inventory[1].count = 10;
    for (int i = 2; i < MAX_INVENTORY; i++) {
        inventory[i].type = ITEM_NONE;
        inventory[i].count = 0;
    }

    // 初始化第一个场景（男主小区1-1）
    current_scene.main_scene = 1;
    current_scene.sub_scene = 1;
    strcpy(current_scene.name, "男主小区（1-1小关）");
    strcpy(current_scene.debuff, "无");
    // 小怪：污染居民、变异宠物
    strcpy(current_scene.normal_enemies[0].name, "污染居民");
    current_scene.normal_enemies[0].hp = 30;
    current_scene.normal_enemies[0].atk = 10;
    current_scene.normal_enemies[0].is_elite = 0;
    strcpy(current_scene.normal_enemies[1].name, "变异宠物");
    current_scene.normal_enemies[1].hp = 25;
    current_scene.normal_enemies[1].atk = 12;
    current_scene.normal_enemies[1].is_elite = 0;
    current_scene.enemy_count = 2;
    // 精英怪：污染楼管
    strcpy(current_scene.elite_enemy.name, "污染楼管");
    current_scene.elite_enemy.hp = 80;
    current_scene.elite_enemy.atk = 15;
    current_scene.elite_enemy.is_elite = 1;
    current_scene.has_elite = 1;

    srand((unsigned int)time(NULL));
    printf("=== 神陨复苏：烬土四人团 ===\n");
    printf("末世降临，克苏鲁污染席卷世界，你作为男主，将在绝望中寻找生机并集结队友！\n");
    printf("当前场景：%s\n", current_scene.name);
    printf("场景Debuff：%s\n", current_scene.debuff);
    printf("===========================\n\n");
}

// 显示队伍状态
void show_team_status() {
    printf("\n【队伍状态】\n");
    for (int i = 0; i < team_count; i++) {
        printf("%s：HP=%d/%d，攻击力=%d，技能冷却=%d回合\n",
               team[i].name, team[i].hp, team[i].max_hp, team[i].atk, team[i].skill_cd);
    }

    printf("\n【生效Buff】\n");
    if (buff_count == 0) {
        printf("无\n");
    } else {
        for (int i = 0; i < buff_count; i++) {
            char buff_name[20];
            switch (buffs[i].type) {
                case HUNGER: strcpy(buff_name, "饥饿（吸血20%）"); break;
                case INTELLECT: strcpy(buff_name, "智力（技能伤害+30%）"); break;
                case DEFENSE: strcpy(buff_name, "防御（减伤15%）"); break;
                case HIDE: strcpy(buff_name, "隐匿（不遇怪）"); break;
                case EARTH: strcpy(buff_name, "大地（防御+50%）"); break;
                case DRAGON: strcpy(buff_name, "龙神之力（伤害翻倍）"); break;
                default: strcpy(buff_name, "未知");
            }
            printf("%s：剩余%d回合\n", buff_name, buffs[i].duration);
        }
    }

    printf("\n【背包道具】\n");
    for (int i = 0; i < MAX_INVENTORY; i++) {
        if (inventory[i].count <= 0) continue;
        char item_name[20];
        switch (inventory[i].type) {
            case FIRST_AID_KIT: strcpy(item_name, "急救包"); break;
            case AMMO: strcpy(item_name, "弹药"); break;
            case RARE_WEAPON: strcpy(item_name, "稀有武器"); break;
            default: strcpy(item_name, "未知道具");
        }
        printf("%s：%d个\n", item_name, inventory[i].count);
    }
    printf("===========================\n");
}

// 添加Buff
void add_buff(BuffType type, int duration, int effect) {
    if (buff_count >= MAX_BUFF) {
        printf("Buff栏已满，无法添加新Buff！\n");
        return;
    }
    for (int i = 0; i < buff_count; i++) {
        if (buffs[i].type == type) {
            buffs[i].duration = duration; // 刷新持续时间
            printf("Buff【%s】持续时间刷新为%d回合！\n", 
                   (type == HUNGER ? "饥饿" : type == INTELLECT ? "智力" : "防御"), duration);
            return;
        }
    }
    buffs[buff_count].type = type;
    buffs[buff_count].duration = duration;
    buffs[buff_count].effect = effect;
    buff_count++;
    printf("获得Buff【%s】，持续%d回合！\n",
           (type == HUNGER ? "饥饿" : type == INTELLECT ? "智力" : "防御"), duration);
}

// 刷新Buff（每回合减少持续时间）
void refresh_buffs() {
    for (int i = 0; i < buff_count; i++) {
        buffs[i].duration--;
        if (buffs[i].duration <= 0) {
            printf("Buff【%s】失效！\n",
                   (buffs[i].type == HUNGER ? "饥饿" : buffs[i].type == INTELLECT ? "智力" : "防御"));
            // 移除失效Buff
            for (int j = i; j < buff_count - 1; j++) {
                buffs[j] = buffs[j + 1];
            }
            buff_count--;
            i--;
        }
    }
}

// 解锁队友
void unlock_team_member(TeamMemberType type) {
    if (team_count >= MAX_TEAM) return;
    TeamMember new_member;
    switch (type) {
        case FEMALE_CLASSMATE:
            new_member.type = FEMALE_CLASSMATE;
            strcpy(new_member.name, "同班女生（远程）");
            new_member.hp = 80;
            new_member.max_hp = 80;
            new_member.atk = 15;
            new_member.skill_cd = 0;
            printf("\n===== 解锁新队友 =====\n");
            printf("你在小吃街遇到了同班女生，她擅长远程弓箭攻击，加入了你的队伍！\n");
            break;
        case MALE_FRIEND:
            new_member.type = MALE_FRIEND;
            strcpy(new_member.name, "死党（坦克）");
            new_member.hp = 120;
            new_member.max_hp = 120;
            new_member.atk = 25;
            new_member.skill_cd = 0;
            printf("\n===== 解锁新队友 =====\n");
            printf("你在学校遇到了死党，他身材魁梧擅长扛伤，加入了你的队伍！\n");
            break;
        case FEMALE_NEIGHBOR:
            new_member.type = FEMALE_NEIGHBOR;
            strcpy(new_member.name, "邻居女生（辅助）");
            new_member.hp = 70;
            new_member.max_hp = 70;
            new_member.atk = 10;
            new_member.skill_cd = 0;
            printf("\n===== 解锁新队友 =====\n");
            printf("你在郊区遇到了邻居女生，她擅长治疗，加入了你的队伍！\n");
            break;
        default: return;
    }
    team[team_count] = new_member;
    team_count++;
}

// 切换场景
void switch_scene(int main_scene, int sub_scene) {
    current_scene.main_scene = main_scene;
    current_scene.sub_scene = sub_scene;
    memset(current_scene.debuff, 0, sizeof(current_scene.debuff));
    current_scene.enemy_count = 0;
    current_scene.has_elite = 0;

    // 根据场景配置数据
    switch (main_scene) {
        case 1: // 男主小区
            sprintf(current_scene.name, "男主小区（1-%d小关）", sub_scene);
            if (sub_scene == 1) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染居民、变异宠物
                strcpy(current_scene.normal_enemies[0].name, "污染居民");
                current_scene.normal_enemies[0].hp = 30;
                current_scene.normal_enemies[0].atk = 10;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "变异宠物");
                current_scene.normal_enemies[1].hp = 25;
                current_scene.normal_enemies[1].atk = 12;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：污染楼管
                strcpy(current_scene.elite_enemy.name, "污染楼管");
                current_scene.elite_enemy.hp = 80;
                current_scene.elite_enemy.atk = 15;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            } else if (sub_scene == 2) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染居民、变异飞虫
                strcpy(current_scene.normal_enemies[0].name, "污染居民");
                current_scene.normal_enemies[0].hp = 30;
                current_scene.normal_enemies[0].atk = 10;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "变异飞虫");
                current_scene.normal_enemies[1].hp = 20;
                current_scene.normal_enemies[1].atk = 8;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                current_scene.has_elite = 0;
            } else if (sub_scene == 3) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染居民（群体）
                strcpy(current_scene.normal_enemies[0].name, "污染居民（群体）");
                current_scene.normal_enemies[0].hp = 35;
                current_scene.normal_enemies[0].atk = 11;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "污染居民（群体）");
                current_scene.normal_enemies[1].hp = 35;
                current_scene.normal_enemies[1].atk = 11;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：污染家庭
                strcpy(current_scene.elite_enemy.name, "污染家庭");
                current_scene.elite_enemy.hp = 120;
                current_scene.elite_enemy.atk = 20;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            }
            break;
        case 2: // 小区小吃街
            sprintf(current_scene.name, "小区小吃街（2-%d小关）", sub_scene);
            if (sub_scene == 1) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染摊主、变异老鼠
                strcpy(current_scene.normal_enemies[0].name, "污染摊主");
                current_scene.normal_enemies[0].hp = 32;
                current_scene.normal_enemies[0].atk = 13;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "变异老鼠");
                current_scene.normal_enemies[1].hp = 22;
                current_scene.normal_enemies[1].atk = 9;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：油炸怪
                strcpy(current_scene.elite_enemy.name, "油炸怪");
                current_scene.elite_enemy.hp = 90;
                current_scene.elite_enemy.atk = 18;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            } else if (sub_scene == 2) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染食客、变异蟑螂
                strcpy(current_scene.normal_enemies[0].name, "污染食客");
                current_scene.normal_enemies[0].hp = 33;
                current_scene.normal_enemies[0].atk = 12;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "变异蟑螂");
                current_scene.normal_enemies[1].hp = 24;
                current_scene.normal_enemies[1].atk = 10;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                current_scene.has_elite = 0;
            } else if (sub_scene == 3) {
                strcpy(current_scene.debuff, "无");
                // 小怪：污染摊主（持武器）
                strcpy(current_scene.normal_enemies[0].name, "污染摊主（持武器）");
                current_scene.normal_enemies[0].hp = 38;
                current_scene.normal_enemies[0].atk = 14;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "污染摊主（持武器）");
                current_scene.normal_enemies[1].hp = 38;
                current_scene.normal_enemies[1].atk = 14;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：烧烤怪（关联西方神话-饥饿魔仆）
                strcpy(current_scene.elite_enemy.name, "烧烤怪（饥饿魔仆化身）");
                current_scene.elite_enemy.hp = 100;
                current_scene.elite_enemy.atk = 22;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            }
            break;
        case 3: // 下水道（带Debuff）
            sprintf(current_scene.name, "下水道（3-%d小关）", sub_scene);
            if (sub_scene == 1) {
                strcpy(current_scene.debuff, "潮湿（移速降低20%，无直接伤害）");
                // 小怪：污染水蚤、深潜者幼体（克苏鲁）
                strcpy(current_scene.normal_enemies[0].name, "污染水蚤");
                current_scene.normal_enemies[0].hp = 28;
                current_scene.normal_enemies[0].atk = 9;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "深潜者幼体");
                current_scene.normal_enemies[1].hp = 30;
                current_scene.normal_enemies[1].atk = 11;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                current_scene.has_elite = 0;
            } else if (sub_scene == 2) {
                strcpy(current_scene.debuff, "潮湿（移速降低20%）");
                // 小怪：污染水蛭、变异蜘蛛
                strcpy(current_scene.normal_enemies[0].name, "污染水蛭");
                current_scene.normal_enemies[0].hp = 26;
                current_scene.normal_enemies[0].atk = 10;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "变异蜘蛛");
                current_scene.normal_enemies[1].hp = 31;
                current_scene.normal_enemies[1].atk = 12;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：污水怪（克苏鲁-黏液聚合体）
                strcpy(current_scene.elite_enemy.name, "污水怪（黏液聚合体）");
                current_scene.elite_enemy.hp = 110;
                current_scene.elite_enemy.atk = 20;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            } else if (sub_scene == 3) {
                strcpy(current_scene.debuff, "潮湿+缺氧（持续扣血5点/回合）");
                // 小怪：污染水生物（群体）
                strcpy(current_scene.normal_enemies[0].name, "污染水生物");
                current_scene.normal_enemies[0].hp = 34;
                current_scene.normal_enemies[0].atk = 13;
                current_scene.normal_enemies[0].is_elite = 0;
                strcpy(current_scene.normal_enemies[1].name, "污染水生物");
                current_scene.normal_enemies[1].hp = 34;
                current_scene.normal_enemies[1].atk = 13;
                current_scene.normal_enemies[1].is_elite = 0;
                current_scene.enemy_count = 2;
                // 精英怪：下水道领主（克苏鲁-下水道眷族）
                strcpy(current_scene.elite_enemy.name, "下水道领主（下水道眷族）");
                current_scene.elite_enemy.hp = 150;
                current_scene.elite_enemy.atk = 25;
                current_scene.elite_enemy.is_elite = 1;
                current_scene.has_elite = 1;
            }
            break;
        // 可继续扩展4-7场景，此处省略（保持代码简洁）
        default:
            strcpy(current_scene.name, "未知场景");
            strcpy(current_scene.debuff, "无");
            break;
    }

    printf("\n===== 场景切换 =====\n");
    printf("进入新场景：%s\n", current_scene.name);
    printf("场景Debuff：%s\n", current_scene.debuff);
    printf("===========================\n");
}

// 战斗系统
void battle() {
    printf("\n【遭遇敌人！战斗开始！】\n");
    // 复制敌人数据（避免修改原场景敌人）
    Enemy normal_enemies[3];
    Enemy elite_enemy;
    int enemy_count = current_scene.enemy_count;
    int has_elite = current_scene.has_elite;
    for (int i = 0; i < enemy_count; i++) {
        normal_enemies[i] = current_scene.normal_enemies[i];
        printf("小怪：%s（HP=%d，ATK=%d）\n", normal_enemies[i].name, normal_enemies[i].hp, normal_enemies[i].atk);
    }
    if (has_elite) {
        elite_enemy = current_scene.elite_enemy;
        printf("精英怪：%s（HP=%d，ATK=%d）\n", elite_enemy.name, elite_enemy.hp, elite_enemy.atk);
    }

    while (1) {
        // 玩家回合
        printf("\n【你的回合】\n");
        printf("请选择操作：\n");
        printf("1. 普通攻击\n");
        printf("2. 使用技能\n");
        printf("3. 使用道具\n");
        printf("4. 逃跑（成功率50%）\n");
        int choice;
        scanf("%d", &choice);

        int damage = 0;
        switch (choice) {
            case 1: // 普通攻击
                for (int i = 0; i < team_count; i++) {
                    // 检查是否有龙神之力Buff（伤害翻倍）
                    int atk = team[i].atk;
                    for (int j = 0; j < buff_count; j++) {
                        if (buffs[j].type == DRAGON) {
                            atk *= 2;
                            break;
                        }
                    }
                    // 选择攻击目标
                    Enemy* target = NULL;
                    if (has_elite && elite_enemy.hp > 0) {
                        target = &elite_enemy;
                    } else {
                        for (int j = 0; j < enemy_count; j++) {
                            if (normal_enemies[j].hp > 0) {
                                target = &normal_enemies[j];
                                break;
                            }
                        }
                    }
                    if (target == NULL) {
                        printf("所有敌人已被击败！\n");
                        goto battle_end;
                    }
                    target->hp -= atk;
                    printf("%s 普通攻击 %s，造成%d点伤害！\n", team[i].name, target->name, atk);
                    // 饥饿Buff（吸血20%）
                    for (int j = 0; j < buff_count; j++) {
                        if (buffs[j].type == HUNGER) {
                            int heal = atk * 0.2;
                            team[i].hp = team[i].hp + heal > team[i].max_hp ? team[i].max_hp : team[i].hp + heal;
                            printf("%s 触发吸血，恢复%dHP！\n", team[i].name, heal);
                            break;
                        }
                    }
                }
                break;
            case 2: // 使用技能
                printf("请选择使用技能的队友：\n");
                for (int i = 0; i < team_count; i++) {
                    char skill_name[20];
                    switch (team[i].type) {
                        case MAIN_CHAR: strcpy(skill_name, "横斩（伤害40）"); break;
                        case FEMALE_CLASSMATE: strcpy(skill_name, "箭雨（伤害35）"); break;
                        case MALE_FRIEND: strcpy(skill_name, "嘲讽（吸引火力）"); break;
                        case FEMALE_NEIGHBOR: strcpy(skill_name, "治愈（恢复30HP）"); break;
                        default: strcpy(skill_name, "无技能");
                    }
                    printf("%d. %s（冷却：%d回合）\n", i+1, team[i].name, team[i].skill_cd);
                }
                int member_choice;
                scanf("%d", &member_choice);
                member_choice--;
                if (member_choice < 0 || member_choice >= team_count) {
                    printf("选择无效！\n");
                    break;
                }
                if (team[member_choice].skill_cd > 0) {
                    printf("%s 技能还在冷却中！\n", team[member_choice].name);
                    break;
                }
                // 释放技能
                switch (team[member_choice].type) {
                    case MAIN_CHAR: {
                        int skill_damage = 40;
                        // 智力Buff（技能伤害+30%）
                        for (int j = 0; j < buff_count; j++) {
                            if (buffs[j].type == INTELLECT) {
                                skill_damage *= 1.3;
                                break;
                            }
                        }
                        // 龙神之力（伤害翻倍）
                        for (int j = 0; j < buff_count; j++) {
                            if (buffs[j].type == DRAGON) {
                                skill_damage *= 2;
                                break;
                            }
                        }
                        Enemy* target = has_elite && elite_enemy.hp > 0 ? &elite_enemy : &normal_enemies[0];
                        target->hp -= skill_damage;
                        printf("%s 释放技能【横斩】，对%s造成%d点伤害！\n",
                               team[member_choice].name, target->name, skill_damage);
                        team[member_choice].skill_cd = 3; // 冷却3回合
                        break;
                    }
                    case FEMALE_CLASSMATE: {
                        int skill_damage = 35;
                        for (int j = 0; j < buff_count; j++) {
                            if (buffs[j].type == INTELLECT) skill_damage *= 1.3;
                            if (buffs[j].type == DRAGON) skill_damage *= 2;
                        }
                        // 箭雨攻击所有小怪
                        for (int j = 0; j < enemy_count; j++) {
                            if (normal_enemies[j].hp > 0) {
                                normal_enemies[j].hp -= skill_damage;
                                printf("%s 释放技能【箭雨】，对%s造成%d点伤害！\n",
                                       team[member_choice].name, normal_enemies[j].name, skill_damage);
                            }
                        }
                        if (has_elite && elite_enemy.hp > 0) {
                            elite_enemy.hp -= skill_damage;
                            printf("%s 释放技能【箭雨】，对%s造成%d点伤害！\n",
                                   team[member_choice].name, elite_enemy.name, skill_damage);
                        }
                        team[member_choice].skill_cd = 2;
                        break;
                    }
                    case MALE_FRIEND:
                        printf("%s 释放技能【嘲讽】，吸引所有敌人火力！\n", team[member_choice].name);
                        team[member_choice].skill_cd = 4;
                        break;
                    case FEMALE_NEIGHBOR:
                        for (int j = 0; j < team_count; j++) {
                            team[j].hp = team[j].hp + 30 > team[j].max_hp ? team[j].max_hp : team[j].hp + 30;
                            printf("%s 释放技能【治愈】，%s 恢复30HP！\n",
                                   team[member_choice].name, team[j].name);
                        }
                        team[member_choice].skill_cd = 5;
                        break;
                }
                break;
            case 3: // 使用道具
                printf("请选择道具：\n");
                printf("1. 急救包（剩余%d个，恢复50HP）\n", inventory[0].count);
                printf("2. 弹药（剩余%d个，提升远程伤害10点/回合，持续2回合）\n", inventory[1].count);
                int item_choice;
                scanf("%d", &item_choice);
                if (item_choice == 1) {
                    if (inventory[0].count <= 0) {
                        printf("急救包已用完！\n");
                        break;
                    }
                    // 选择治疗目标
                    printf("请选择治疗对象：\n");
                    for (int i = 0; i < team_count; i++) {
                        printf("%d. %s（HP=%d/%d）\n", i+1, team[i].name, team[i].hp, team[i].max_hp);
                    }
                    int target_choice;
                    scanf("%d", &target_choice);
                    target_choice--;
                    team[target_choice].hp = team[target_choice].hp + 50 > team[target_choice].max_hp ? team[target_choice].max_hp : team[target_choice].hp + 50;
                    inventory[0].count--;
                    printf("使用急救包，%s 恢复50HP！当前HP：%d/%d\n",
                           team[target_choice].name, team[target_choice].hp, team[target_choice].max_hp);
                } else if (item_choice == 2) {
                    if (inventory[1].count <= 0) {
                        printf("弹药已用完！\n");
                        break;
                    }
                    add_buff(INTELLECT, 2, 30); // 提升技能伤害30%，持续2回合
                    inventory[1].count--;
                } else {
                    printf("选择无效！\n");
                }
                break;
            case 4: // 逃跑
            {
                int escape = rand() % 2;
                if (escape) {
                    printf("逃跑成功！\n");
                    return;
                } else {
                    printf("逃跑失败！\n");
                    break;
                }
            }
            default:
                printf("选择无效！\n");
                break;
        }

        // 检查敌人是否全部被击败
        int all_enemy_dead = 1;
        if (has_elite && elite_enemy.hp > 0) all_enemy_dead = 0;
        for (int i = 0; i < enemy_count; i++) {
            if (normal_enemies[i].hp > 0) all_enemy_dead = 0;
        }
        if (all_enemy_dead) {
            printf("\n【战斗胜利！】\n");
            // 精英怪掉落Buff（如烧烤怪掉落饥饿Buff）
            if (has_elite) {
                if (strcmp(elite_enemy.name, "烧烤怪（饥饿魔仆化身）") == 0) {
                    add_buff(HUNGER, 3, 20); // 吸血20%，持续3回合
                } else if (strcmp(elite_enemy.name, "污染山神分身") == 0) {
                    add_buff(EARTH, 5, 50); // 防御+50%，持续5回合
                }
            }
            // 随机获得道具
            int item_drop = rand() % 3;
            switch (item_drop) {
                case 0:
                    inventory[0].count++;
                    printf("获得急救包1个！当前数量：%d\n", inventory[0].count);
                    break;
                case 1:
                    inventory[1].count += 5;
                    printf("获得弹药5个！当前数量：%d\n", inventory[1].count);
                    break;
                default:
                    printf("未获得道具...\n");
                    break;
            }
            goto battle_end;
        }

        // 敌人回合
        printf("\n【敌人回合】\n");
        // 缺氧Debuff持续扣血
        if (strcmp(current_scene.debuff, "潮湿+缺氧（持续扣血5点/回合）") == 0) {
            for (int i = 0; i < team_count; i++) {
                team[i].hp -= 5;
                printf("%s 受到缺氧伤害，HP-5！当前HP：%d\n", team[i].name, team[i].hp);
                if (team[i].hp <= 0) {
                    printf("%s 阵亡！游戏结束！\n", team[i].name);
                    game_over = 1;
                    return;
                }
            }
        }
        // 小怪攻击
        for (int i = 0; i < enemy_count; i++) {
            if (normal_enemies[i].hp <= 0) continue;
            // 选择攻击目标（嘲讽技能优先攻击死党）
            int target_idx = 0;
            for (int j = 0; j < team_count; j++) {
                if (team[j].type == MALE_FRIEND && team[j].hp > 0) {
                    // 检查是否被嘲讽
                    if (team[j].skill_cd > 0 && team[j].skill_cd <= 4) {
                        target_idx = j;
                        break;
                    }
                }
            }
            // 计算防御Buff减伤
            int enemy_atk = normal_enemies[i].atk;
            for (int j = 0; j < buff_count; j++) {
                if (buffs[j].type == DEFENSE) {
                    enemy_atk *= 0.85; // 减伤15%
                } else if (buffs[j].type == EARTH) {
                    enemy_atk *= 0.5; // 减伤50%
                }
            }
            team[target_idx].hp -= enemy_atk;
            printf("%s 攻击 %s，造成%d点伤害！\n",
                   normal_enemies[i].name, team[target_idx].name, enemy_atk);
            if (team[target_idx].hp <= 0) {
                printf("%s 阵亡！游戏结束！\n", team[target_idx].name);
                game_over = 1;
                return;
            }
        }
        // 精英怪攻击
        if (has_elite && elite_enemy.hp > 0) {
            int target_idx = 0;
            for (int j = 0; j < team_count; j++) {
                if (team[j].type == MALE_FRIEND && team[j].hp > 0) {
                    target_idx = j;
                    break;
                }
            }
            int enemy_atk = elite_enemy.atk;
            for (int j = 0; j < buff_count; j++) {
                if (buffs[j].type == DEFENSE) enemy_atk *= 0.85;
                if (buffs[j].type == EARTH) enemy_atk *= 0.5;
            }
            team[target_idx].hp -= enemy_atk;
            printf("%s 攻击 %s，造成%d点伤害！\n",
                   elite_enemy.name, team[target_idx].name, enemy_atk);
            if (team[target_idx].hp <= 0) {
                printf("%s 阵亡！游戏结束！\n", team[target_idx].name);
                game_over = 1;
                return;
            }
        }

        // 刷新技能冷却和Buff
        for (int i = 0; i < team_count; i++) {
            if (team[i].skill_cd > 0) team[i].skill_cd--;
        }
        refresh_buffs();
        show_team_status();
    }

battle_end:
    // 刷新技能冷却和Buff
    for (int i = 0; i < team_count; i++) {
        if (team[i].skill_cd > 0) team[i].skill_cd--;
    }
    refresh_buffs();
    // 解锁队友（场景2-3通关解锁同班女生，4-3解锁死党，6-3解锁邻居女生）
    if (current_scene.main_scene == 2 && current_scene.sub_scene == 3 && team_count == 1) {
        unlock_team_member(FEMALE_CLASSMATE);
    } else if (current_scene.main_scene == 4 && current_scene.sub_scene == 3 && team_count == 2) {
        unlock_team_member(MALE_FRIEND);
    } else if (current_scene.main_scene == 6 && current_scene.sub_scene == 3 && team_count == 3) {
        unlock_team_member(FEMALE_NEIGHBOR);
    }
}

// 探索场景（搜索资源+随机遇敌）
void explore() {
    printf("\n【开始探索场景】\n");
    // 检查隐匿Buff（不遇怪）
    int no_battle = 0;
    for (int i = 0; i < buff_count; i++) {
        if (buffs[i].type == HIDE) {
            no_battle = 1;
            printf("隐匿Buff生效，未遇到敌人！\n");
            break;
        }
    }
    if (!no_battle) {
        int encounter = rand() % 2; // 50%几率遇敌
        if (encounter) {
            battle();
            return;
        } else {
            printf("未遇到敌人，开始搜索资源...\n");
        }
    }

    // 搜索资源
    int resource_type = rand() % 4;
    switch (resource_type) {
        case 0:
            inventory[0].count++;
            printf("找到急救包1个！当前数量：%d\n", inventory[0].count);
            break;
        case 1:
            inventory[1].count += 5;
            printf("找到弹药5个！当前数量：%d\n", inventory[1].count);
            break;
        case 2:
            if (inventory[2].type == ITEM_NONE) {
                inventory[2].type = RARE_WEAPON;
                inventory[2].count = 1;
                printf("找到稀有武器！攻击力永久+10！\n");
                for (int i = 0; i < team_count; i++) {
                    team[i].atk += 10;
                }
            } else {
                printf("找到破损的武器，无价值...\n");
            }
            break;
        case 3:
            printf("触发神话事件！\n");
            // 随机触发中国神话正面事件
            int myth_event = rand() % 3;
            switch (myth_event) {
                case 0:
                    printf("文曲星残魂出现，获得智力Buff（技能伤害+30%，持续3回合）！\n");
                    add_buff(INTELLECT, 3, 30);
                    break;
                case 1:
                    printf("智慧天使出现，获得防御Buff（减伤15%，持续4回合）！\n");
                    add_buff(DEFENSE, 4, 15);
                    break;
                case 2:
                    printf("森林精灵出现，获得隐匿Buff（不遇怪，持续2回合）！\n");
                    add_buff(HIDE, 2, 0);
                    break;
            }
            break;
    }

    // 刷新Buff
    refresh_buffs();
}

// 主游戏循环
int main() {
    init_game();
    while (!game_over) {
        show_team_status();
        printf("\n请选择操作：\n");
        printf("1. 探索场景（可能遇敌/搜索资源）\n");
        printf("2. 前往下一小关\n");
        printf("3. 退出游戏\n");
        int choice;
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                explore();
                break;
            case 2:
                // 切换到下一小关
                if (current_scene.sub_scene < 3) {
                    switch_scene(current_scene.main_scene, current_scene.sub_scene + 1);
                } else {
                    if (current_scene.main_scene < 7) {
                        switch_scene(current_scene.main_scene + 1, 1);
                    } else {
                        printf("已通关所有场景！游戏结束！\n");
                        game_over = 1;
                    }
                }
                break;
            case 3:
                printf("退出游戏成功！\n");
                game_over = 1;
                break;
            default:
                printf("选择无效！请重新选择：\n");
                break;
        }
    }
    return 0;
}
