#pragma once
#include <entt.hpp>
//#include "SF/Contexts/SceneContext.h"
#include "SF/Maths/Maths.h" 

namespace SF {

struct Entity;
struct TRS; 


#ifdef ENGINE_BUILD
    struct SceneContext;
    void InitEntityScene(SceneContext& scene);
    SceneContext& GetScene();      // hidden from consumers 

    struct PhysicsContext;
    void InitEntityPhysics(PhysicsContext& physics);
    PhysicsContext& GetPhysics();      // hidden from consumers
#endif



template<typename T, typename... Args>
concept HasOnAdd = requires(entt::registry& r, entt::entity e, Args&&... args) {
    { T::on_add(r, e, std::forward<Args>(args)...) } -> std::same_as<T*>;
};



struct Entity
{
    entt::entity  ID    { entt::null };
    //SceneContext* Scene { nullptr };
    entt::registry* Registry = nullptr;

    template<typename T, typename... Args>
    T* Add(Args&&... args)
    {
        if constexpr (HasOnAdd<T, Args...>)
        {
            return T::on_add(*Registry, ID, std::forward<Args>(args)...);
        }
        else
        {
            return &Registry->emplace<T>(ID, std::forward<Args>(args)...);
        }
    }  

    
    template<typename T, typename... Args>
    T* TryAdd(Args&&... args)
    {
        if (Has<T>()) return TryGet<T>();
        return Add<T>(std::forward<Args>(args)...);
    }


    template<typename T>
    T& Get()
    {
        return Registry->get<T>(ID);
    }   
    
    template<typename T>
    T* TryGet()
    {
        return Registry->try_get<T>(ID);
    }

    template<typename T>
    bool Has()
    {
        return Registry->all_of<T>(ID);
    }

    template<typename T>
    void Remove()
    {
        Registry->remove<T>(ID);
    }   

    bool operator== (Entity& other){
        return (ID == other.ID && Registry == other.Registry);
    }

    void SetPosition(const Maths::Vec3& position);
    void SetRotation(const Maths::Quat& rotation);
    void SetScale(const Maths::Vec3& scale);
    void SetTransform(const Maths::Mat4& transform); 
    void SetTransform(const TRS& trs);

    void MovePosition(const Maths::Vec3& position);

    const TRS*     GetTransform() const;
    const Maths::Vec3* GetPosition()  const;
    const Maths::Quat* GetRotation()  const;
    const Maths::Vec3* GetScale()     const; 



    // Normally, Setting/modifying the transforms/positions through other methods will instantly update, and 
    // then send a command to the physics thread notifying of this update it there is a physics component.
    // Then, this 'entity' won't be updated by the physics thread until the right scene sync id is received
    // from the physics thread.   
    //
    // This method below skips this, allowing constant physics driven movement.
    // SetPhysicsResult() is used to update physics without going through the 
    // 'Scene->Entities.patch<TransformComponent>(ID);' to avoid delaying physics updates.
    void SetPhysicsResult(const Maths::Vec3& position, const Maths::Quat& rotation);
};

} // namespace SF
