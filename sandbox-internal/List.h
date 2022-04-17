#pragma once

template<typename T>
class List
{
    uintptr_t m_Address;
    //std::vector<T> m_Items;

public:
    List<T>(uintptr_t address)
    {
        m_Address = address;

        uintptr_t arrayAddress = ArrayAddress();

        int size = Size();
        /*for (size_t i = 0; i < size; i++)
        {
            T* item = *(T**)(arrayAddress + 0x20 + sizeof(T) * i);
            m_Items.push_back(*item);
        }*/
    }

    int Size()
    {
        return *(int*)(m_Address + 0x18);
    }

    uintptr_t ArrayAddress()
    {
        return *(uintptr_t*)(m_Address + 0x10);
    }

    T* At(int index)
    {
        return (T*)(ArrayAddress() + 0x20 + sizeof(T) * index);
    }
};
