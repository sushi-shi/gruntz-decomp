#ifndef GRUNTZ_WWD_DYNAMICMGRMACROS_H
#define GRUNTZ_WWD_DYNAMICMGRMACROS_H

#define REGISTER_CHILD_OBJECT_ID(obj) m_registeredGameObjectsById[WwdKey(obj)] = obj

#define PLACE_OBJECT_RECT(dst, object, rect)                                                       \
    (dst).left = (object)->rect.left + (object)->m_screenX;                                        \
    (dst).top = (object)->rect.top + (object)->m_screenY;                                          \
    (dst).right = (object)->rect.right + (object)->m_screenX;                                      \
    (dst).bottom = (object)->rect.bottom + (object)->m_screenY

#define REMOVE_ACTIVE_OBJECT_AT(pos, obj)                                                          \
    m_list.RemoveAt(pos);                                                                          \
    m_activeGameObjectsById.RemoveKey(WwdKey(obj))

#endif // GRUNTZ_WWD_DYNAMICMGRMACROS_H
