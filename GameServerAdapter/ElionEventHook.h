// ElionEventHook.h
#ifndef __ELION_EVENT_HOOK_H__
#define __ELION_EVENT_HOOK_H__

#pragma once

void ElionHook_Move(int aIndex, uint8_t x, uint8_t y);
void ElionHook_Attack(int aIndex, int targetIndex, int damage, uint8_t flag);
void ElionHook_Chat(int aIndex, const char* message);
void ElionHook_ViewportAdd(int aIndex, int targetIndex);
void ElionHook_ViewportRemove(int aIndex, int targetIndex);
void ElionHook_LevelUp(int aIndex, uint16_t newLevel);
void ElionHook_Die(int aIndex, int killerIndex);
void ElionHook_ItemDrop(uint16_t itemIndex, uint16_t itemType, uint8_t x, uint8_t y);
void ElionHook_ItemPick(int aIndex, uint16_t itemIndex);
void ElionHook_Notice(const char* message);
void ElionHook_PlayerEnter(int aIndex);
void ElionHook_PlayerLeave(int aIndex);

#endif