#ifndef GRUNTZ_GRUNTCONFIGMACROS_H
#define GRUNTZ_GRUNTCONFIGMACROS_H

#define LOAD_GRUNT_TOOL_REACH()                                                                    \
    {                                                                                              \
        i32 radius = g_ButeMgr.GetInt(m_animSetName, "ToolAA", 1);                                 \
        m_toolAA = CRect(-radius, -radius, radius, radius);                                        \
    }

#endif // GRUNTZ_GRUNTCONFIGMACROS_H
