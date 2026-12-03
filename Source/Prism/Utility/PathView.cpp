/*
 * Created by v1tr10l7 on 23.01.2025.
 * Copyright (c) 2024-2025, Szymon Zemke <v1tr10l7@proton.me>
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */
#include <Prism/Core/Types.hpp>

// The kernel's limit when built inside its tree, 255 otherwise.
#if PRISM_TARGET_CRYPTIX != 0 && __has_include(<API/Limits.hpp>)
    #include <API/Limits.hpp>
    #define PRISM_MAX_PATH Limits::MAX_PATH_LENGTH
#else
    #define PRISM_MAX_PATH 255
#endif
import Prism.String.Formatter;
import Prism.String.String;
import Prism.String.StringView;
import Prism.Containers.Vector;
import Prism.Utility.PathView;


namespace Prism
{
    bool PathView::ValidateLength() { return m_Path.Size() < PRISM_MAX_PATH; }

    StringView PathView::BaseName() const
    {
        if (m_Path.Empty()) return ""_sv;

        usize end = m_Path.FindLastNotOf('/');
        // path was only slashes
        if (end == StringView::NPos) return {};

        usize start = m_Path.FindLastOf('/', end);
        if (start == StringView::NPos) return Substr(0, end + 1);

        return Substr(start + 1, end - start);
    }
    StringView PathView::ParentName() const
    {
        if (m_Path.Empty()) return ""_sv;

        usize end = FindLastNotOf('/');
        if (end == NPos) return ""_sv;

        usize lastSlash = FindLastOf('/', end);
        // no parent
        if (lastSlash == NPos) return ""_sv;

        usize parentEnd = FindLastNotOf('/', lastSlash);
        if (parentEnd == NPos) return ""_sv;

        usize parentStart = FindLastOf('/', parentEnd);
        if (parentStart == NPos) parentStart = 0;
        else parentStart++;

        return Substr(parentStart, parentEnd - parentStart + 1);
    }
    PathView PathView::ParentPath() const
    {
        if (Empty()) return ""_pv;

        usize end = FindLastNotOf('/');
        if (end == NPos) return ""_pv;

        usize slash = FindLastOf('/', end);
        if (slash == NPos) return ""_pv;

        return Substr(0, slash);
    }
    StringView PathView::Extension() const
    {
        auto  base = BaseName();
        usize dot  = base.FindLastOf('.');

        // no extension or hidden file
        if (dot == NPos || dot == 0 || dot == base.Size() - 1) return ""_sv;

        // `dot` indexes the base name, not the whole path.
        return base.Substr(dot + 1);
    }
}; // namespace Prism
