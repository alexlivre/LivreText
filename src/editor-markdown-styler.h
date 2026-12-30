/* editor-markdown-styler.h
 *
 * Copyright 2026 AlexLivre
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 * SPDX-License-Identifier: GPL-3.0-or-later
 */

#pragma once

#include <gtksourceview/gtksource.h>

#include "editor-types.h"

G_BEGIN_DECLS

#define EDITOR_TYPE_MARKDOWN_STYLER (editor_markdown_styler_get_type())

G_DECLARE_FINAL_TYPE (EditorMarkdownStyler, editor_markdown_styler, EDITOR, MARKDOWN_STYLER, GObject)

EditorMarkdownStyler *editor_markdown_styler_new        (EditorDocument       *document);
gboolean              editor_markdown_styler_get_active (EditorMarkdownStyler *self);
void                  editor_markdown_styler_set_active (EditorMarkdownStyler *self,
                                                         gboolean              active);
gboolean              editor_markdown_styler_is_markdown(GtkSourceLanguage    *language);

G_END_DECLS
