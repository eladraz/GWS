/*
 * Copyright (c) 2000-2007, Elad Raz. All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 *
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation
 * and/or other materials provided with the distribution.
 *
 * Neither the name of the copyright holder nor the names of its contributors
 * may be used to endorse or promote products derived from this software
 * without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE
 */

#ifndef __TBA_STL_GWS_MENU_H
#define __TBA_STL_GWS_MENU_H
/*
 * menu.h
 *
 * Declare the 'menu' concept.
 *
 * Author: Elad Raz <e@eladraz.com>
 */
#include "xStl/types.h"
#include "xStl/data/string.h"
#include "xStl/data/list.h"
#include "xStl/utils/callbacker.h"
#include "GWS/gwsdef.h"

/*
 * Base class for the implementation-specific attributes of a menu node.
 * Implementations derive from it and attach their data to each node.
 */
class cMenuAttributes
{
public:
    /*
     * Virtual destructor, so derived attributes are deleted correctly.
     */
    virtual ~cMenuAttributes() {}
};


/*
 * class cMenu
 *
 * The menus are list of command connecting to the main-window. The menu can be
 * a normal Win32 menu which is a list of titles containing one or more commands
 * But it can also be a toolbar, which is a set of icons sending up commands.
 *
 * The class can be constructed at any way. It may contain a window or a docking
 * windows. The menu has a build-in communication with the 'main-window' to dock
 * or to create the window on.
 *
 * Inside  the window the  class implementation can have whatever the designer
 * wants. The most important thing is that the menu sending the message to the
 * main-window only (using onCommand() facility). The main-window can dispatch
 * the messages to a function calls. For example: The menu containing one item
 * which is the 'exit' button. When pressing the 'exit' button, the cMenu send
 * an 'GWS_COMMANDS_EXIT' command. The main-window exits.
 *
 * Each menu item as a unique handle which is setup at the creation time.  The
 * handle is a unique value in the system and used as an index to setting info
 * about the menu.
 *
 * The menu is divided into two parts: Creation and Display.
 * The creation is how to construct the menu. Creating the recursive menu tree
 * which a node can be either a sub-menu or a button. The leafs (Button) has a
 * command to be send. Each node has it's title and attribute class (according
 * to the implementation).
 * The display is the control (which can be dockable or just a window).  Skins
 * should link the menu to the implementation code.
 *
 *
 * Author: Elad Raz <e@eladraz.com>
 */
class cMenu
{
public:
    // The handle type
    typedef uint32 MenuHandle;

    // The invalid menu handle
    enum { INVALID_HANDLE = 0xFFFFFFFF };

    /*
     * Virtual destructor.
     */
    virtual ~cMenu();

    /*
     * Connect the menu into a parent main-window. After this function the menu
     * window should be constructed and display at the 'parent' air-space.
     * The commands from the menu should be send to the 'parent'.
     * See cMainWindow for communication functions.
     *
     * parent - The parent object for this menu.
     *
    virtual initMenu(const cMainWindow* parent) = 0;
     */

protected:
    /*
     * The types of the nodes for the menu
     */
    enum cMenuNodeType
    {
        // The type of the node is divider. Divider are items which cannot be
        // clicked over them.
        MenuTypeDivider = 0,
        // The type of the node is sub-menu. Sub-menu doesn't sends commands
        // instead this buttons open a new sub-menu.
        MenuTypeSubMenu = 1,
        // The type of the menu is a leaf. Leafs sends commands.
        MenuTypeLeaf    = 2
    };

    /*
     * The data-struct which is used for the menu-recursive tree
     */
    class cMenuNode
    {
    public:
        /*
         * Default constructor. Init the node.
         */
        cMenuNode();

        // The name for the node button.
        cString m_name;
        // The attribute for the node. Depends on the implementation
        cSmartPtr<cMenuAttributes> m_attributes;
        // Type of the menu-node
        cMenuNodeType m_type;
        // The sub-menu. Only if the type is equal to MenuTypeSubMenu this
        // variable is in used.
        cList<cMenuNode> m_subMenu;
        // Is the menu enable or not. True means enabled.
        bool m_isEnable;
        // The callback command
        commandType m_command;
        // The ID for the menu.
        MenuHandle m_id;
    };

    // The main-menu struct
    cList<cMenuNode> m_menu;
};

#endif // __TBA_STL_GWS_MENU_H
