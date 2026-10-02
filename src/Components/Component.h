//#pragma once
//
//#include <cstddef>
//
//class GameObject;
//
//// Used being easier to read
//using ComponentTypeId = std::size_t;
//
//inline ComponentTypeId NextComponentTypeId()
//{
//    static ComponentTypeId counter = 0;
//    return counter++;
//}
//
//// Every component has its own id
//template<typename T>
//ComponentTypeId GetComponentTypeId()
//{
//    static const ComponentTypeId id = NextComponentTypeId();
//    return id;
//}
//
//// Base Class of all the components
//class Component
//{
//public:
//    virtual ~Component() = default;
//
//    virtual void Awake() {}
//    virtual void Start() {}
//    virtual void Update(float dt) {}
//    virtual void OnDestroy() {}
//
//public:
//    GameObject* gameObject = nullptr; // Is the GameObject and it't assign by GameObject::AddComponent
//    ComponentTypeId typeId = static_cast<ComponentTypeId>(-1); // Assign by GameObject::AddComponent
//    bool enabled = true;
//};
