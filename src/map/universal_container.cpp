/*
===========================================================================

  Copyright (c) 2010-2015 Darkstar Dev Teams

  This program is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see http://www.gnu.org/licenses/

===========================================================================
*/

#include "universal_container.h"
#include "entities/base_entity.h"
#include "utils/itemutils.h"

CUContainer::CUContainer()
{
    Clean();
}

// Delivery box items are owned by the container, so free any still held when the character goes away
CUContainer::~CUContainer()
{
    Clean();
}

/************************************************************************
 *                                                                       *
 *  Clean the container                                                  *
 *                                                                       *
 ************************************************************************/

void CUContainer::Clean()
{
    if (m_ContainerType == UCONTAINER_SEND_DELIVERYBOX || m_ContainerType == UCONTAINER_RECV_DELIVERYBOX)
    {
        for (uint8 i = 0; i < UCONTAINER_SIZE; ++i)
        {
            destroy(m_PItem[i]);
        }
    }

    m_ContainerType = UCONTAINER_EMPTY;

    m_lock   = false;
    m_count  = 0;
    m_target = 0;

    m_PItem.clear();
    m_PItem.resize(UCONTAINER_SIZE, nullptr);
}

/************************************************************************
 *                                                                       *
 *  Find out the purpose of the exchange                                 *
 *                                                                       *
 ************************************************************************/

auto CUContainer::GetTarget() const -> uint16
{
    return m_target;
}

/************************************************************************
 *                                                                       *
 *  Set the purpose of the exchange                                      *
 *                                                                       *
 ************************************************************************/

void CUContainer::SetTarget(uint16 Target)
{
    m_target = Target;
}

/************************************************************************
 *                                                                       *
 *  Get the current container type                                       *
 *                                                                       *
 ************************************************************************/

auto CUContainer::GetType() -> UCONTAINERTYPE
{
    return m_ContainerType;
}

/************************************************************************
 *                                                                       *
 *  Set the current container type                                       *
 *                                                                       *
 ************************************************************************/

void CUContainer::SetType(UCONTAINERTYPE Type)
{
    if (m_ContainerType != UCONTAINER_EMPTY)
    {
        ShowWarning("Attempting to set Type of container that has previous value configured.");
        return;
    }

    m_ContainerType = Type;
}

/************************************************************************
 *                                                                       *
 *  Prohibit changing the contents of the container                      *
 *                                                                       *
 ************************************************************************/

void CUContainer::SetLock()
{
    m_lock = true;
}

/************************************************************************
 *                                                                       *
 *  Unlock the container                                                 *
 *                                                                       *
 ************************************************************************/

void CUContainer::UnLock()
{
    m_lock = false;
}

/************************************************************************
 *                                                                       *
 *  Check if the container is locked                                     *
 *                                                                       *
 ************************************************************************/

auto CUContainer::IsLocked() const -> bool
{
    return m_lock;
}

/************************************************************************
 *                                                                       *
 *  Check if the container is empty                                      *
 *                                                                       *
 ************************************************************************/

auto CUContainer::IsContainerEmpty() -> bool
{
    return (m_ContainerType == UCONTAINER_EMPTY);
}

/************************************************************************
 *                                                                       *
 *  Check if slot in the container is empty                              *
 *                                                                       *
 ************************************************************************/

auto CUContainer::IsSlotEmpty(uint8 slotID) -> bool
{
    if (slotID < m_PItem.size())
    {
        return m_PItem[slotID] == nullptr;
    }
    return true;
}

/************************************************************************
 *                                                                       *
 *  Add an item to the specified container slot                          *
 *                                                                       *
 ************************************************************************/

auto CUContainer::SetItem(uint8 slotID, CItem* PItem) -> bool
{
    if (slotID < m_PItem.size() && !m_lock)
    {
        if (PItem != nullptr && m_PItem[slotID] == nullptr)
        {
            m_count++;
        }
        if (PItem == nullptr && m_PItem[slotID] != nullptr)
        {
            m_count--;
        }

        m_PItem[slotID] = PItem;
        return true;
    }
    return false;
}

void CUContainer::SetSize(uint8 size)
{
    m_PItem.resize(size, nullptr);
}

void CUContainer::ClearSlot(uint8 slotID)
{
    if (slotID < m_PItem.size())
    {
        m_PItem[slotID] = nullptr;
    }
}

/************************************************************************
 *                                                                       *
 *  Find out the number of items in the container                        *
 *                                                                       *
 ************************************************************************/

auto CUContainer::GetItemsCount() const -> uint8
{
    return m_count;
}

/************************************************************************
 *                                                                       *
 *  Receive an item from the specified container cell                    *
 *                                                                       *
 ************************************************************************/

auto CUContainer::GetItem(uint8 slotID) -> CItem*
{
    if (slotID < m_PItem.size())
    {
        return m_PItem[slotID];
    }
    return nullptr;
}
