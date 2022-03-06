#include "GameObject.h"

// x64 only

#define O_GOM_NODE_PREVIOUS 0x0
#define O_GOM_NODE_NEXT 0x8
#define O_GOM_NODE_DATA 0x10

#define O_GOM_TAGGED_NODES 0x8
#define O_GOM_MAINCAMERA_TAGGED_NODES 0x10
#define O_GOM_ACTIVE_NODES 0x28

struct base_object_t
{
    uint64_t previousObjectLink; //0x0000
    uint64_t nextObjectLink; //0x0008
    uint64_t object; //0x0010
};

struct game_object_manager_t
{
    uint64_t lastTaggedObject; //0x0
    uint64_t taggedObjects; //0x8
    uint64_t lastMainCameraTagged; // 0x10
    uint64_t MainCameraTagged; // 0x18
    uint64_t lastActiveObject; //0x20
    uint64_t activeObjects; // 0x28
};

bool GameObject::FindByName(std::string name, GameObject& gameObject)
{
    // Iterate active nodes
    auto active_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_ACTIVE_NODES);

    if (active_node != MemoryContext::Instance()->ReadPointer(active_node + O_GOM_NODE_NEXT))
    {
        // Check if there are active nodes
        const auto first_node = active_node;

        while (true)
        {
            const auto node_data = MemoryContext::Instance()->Read<uintptr_t>(active_node + O_GOM_NODE_DATA);
            auto current = GameObject(node_data);

            // Check GameObject for matching name
            if (current.Name().find(name) != std::string::npos)
            {
                gameObject = current;
                return true;
            }

            active_node = MemoryContext::Instance()->ReadPointer(active_node + O_GOM_NODE_NEXT);

            // No more active nodes
            if (active_node == first_node)
            {
                break;
            }
        }
    }

    // Iterate tagged nodes
    auto tagged_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_TAGGED_NODES);

    while (tagged_node != g_GOM)
    {
        const auto node_data = MemoryContext::Instance()->Read<uintptr_t>(g_GOM + O_GOM_NODE_DATA);
        auto current = GameObject(node_data);

        // Check GameObjet for matching name
        if (current.Name().find(name) != std::string::npos)
        {
            gameObject = current;
            return true;
        }

        tagged_node = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_NEXT);
    }

    return false;
}

bool GameObject::FindWithTag(uint16_t tag, GameObject& gameObject)
{
    auto tagged_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_TAGGED_NODES);

    // No tagged nodes
    if (tagged_node == g_GOM)
    {
        return false;
    }

    while (tagged_node != g_GOM)
    {
        const auto node_data = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_DATA);
        auto current = GameObject(node_data);

        if (current.Tag() == tag)
        {
            gameObject = current;
            return true;
        }

        tagged_node = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_NEXT);
    }

    return false;
}

std::vector<uintptr_t> GameObject::FindActiveObjects(int limit)
{
    std::vector<uintptr_t> active_objects;

    auto active_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_ACTIVE_NODES);

    // No active nodes
    if (active_node == MemoryContext::Instance()->ReadPointer(active_node + O_GOM_NODE_NEXT))
    {
        return active_objects;
    }

    auto first_node = active_node;
    auto count = 0;

    while (true)
    {
        const auto node_data = MemoryContext::Instance()->ReadPointer(active_node + O_GOM_NODE_DATA);

        active_node = MemoryContext::Instance()->ReadPointer(active_node + O_GOM_NODE_NEXT);

        if (active_node == first_node || limit == count)
        {
            break;
        }
        else
        {
            active_objects.push_back(node_data);
            ++count;
        }
    }

    // last is junk (remove here or push only after checking for loop break)
    //active_objects.pop_back();

    return active_objects;
}

std::vector<uintptr_t> GameObject::FindTaggedObjects()
{
    std::vector<uintptr_t> tagged_objects;

    auto tagged_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_TAGGED_NODES);

    while (tagged_node != g_GOM)
    {
        const auto node_data = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_DATA);

        tagged_objects.push_back(node_data);

        tagged_node = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_NEXT);
    }

    return tagged_objects;
}

std::vector<GameObject> GameObject::FindGameObjectsWithTag(int16_t tag)
{
    std::vector<GameObject> tagged_objects;

    if (tag == 5)
    {
        // todo: tag "Main Camera", find all and return?
    }
    else if (tag == 0)
    {
        // todo: return all active or empty?
    }

    // or just filter all tagged nodes?

    auto tagged_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_TAGGED_NODES);

    while (tagged_node != g_GOM)
    {
        const auto node_data = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_DATA);

        auto go = GameObject(node_data);

        if (go.Tag() == tag)
        {
            tagged_objects.push_back(go);
        }

        tagged_node = MemoryContext::Instance()->ReadPointer(tagged_node + O_GOM_NODE_NEXT);
    }

    return tagged_objects;
}

bool GameObject::FindMainCamera(GameObject& gameObject)
{
    const auto camera_tagged_node = MemoryContext::Instance()->ReadPointer(g_GOM + O_GOM_MAINCAMERA_TAGGED_NODES);

    // No camera tagged nodes
    if (camera_tagged_node == MemoryContext::Instance()->ReadPointer(camera_tagged_node + O_GOM_NODE_NEXT))
    { 
        return false;
    }

    auto camera_node = camera_tagged_node;

    while (true)
    {
        const auto node_data = MemoryContext::Instance()->ReadPointer(camera_node + O_GOM_NODE_DATA);
        auto current = GameObject(node_data);

        // only 1 camera with tag at same moment?
        if (current.Tag() == 5)
        {
            gameObject = current;
            return true;
        }

        camera_node = MemoryContext::Instance()->ReadPointer(camera_node + O_GOM_NODE_NEXT);

        if (camera_node == camera_tagged_node)
        {
            break;
        }
    }

    return false;
}
