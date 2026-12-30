/* editor-markdown-styler.c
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

#define G_LOG_DOMAIN "editor-markdown-styler"

#include "config.h"

#include <adwaita.h>
#include <stdarg.h>
#include <string.h>

#include "editor-document-private.h"
#include "editor-markdown-styler.h"

#define MAX_MARKDOWN_CHARS (1024 * 1024)
#define NUM_HEADING_LEVELS 6

struct _EditorMarkdownStyler
{
  GObject         parent_instance;

  EditorDocument *document;
  gulong          changed_handler;
  gulong          scheme_handler;
  gulong          dark_handler;
  guint           idle_source;

  GtkTextTag     *tag_quote;
  GtkTextTag     *tag_list;
  GtkTextTag     *tag_hr;
  GtkTextTag     *tag_code_block;
  GtkTextTag     *tag_heading[NUM_HEADING_LEVELS];
  GtkTextTag     *tag_bold;
  GtkTextTag     *tag_italic;
  GtkTextTag     *tag_bold_italic;
  GtkTextTag     *tag_strike;
  GtkTextTag     *tag_link;
  GtkTextTag     *tag_code;
  GtkTextTag     *tag_marker;

  guint           active : 1;
};

G_DEFINE_FINAL_TYPE (EditorMarkdownStyler, editor_markdown_styler, G_TYPE_OBJECT)

static gboolean
is_dark_scheme (EditorMarkdownStyler *self)
{
  GtkSourceStyleScheme *scheme;
  GtkSourceStyle *style;

  if (self->document != NULL &&
      (scheme = gtk_source_buffer_get_style_scheme (GTK_SOURCE_BUFFER (self->document))))
    {
      style = gtk_source_style_scheme_get_style (scheme, "text");
      if (style != NULL)
        {
          g_autofree char *bg = NULL;
          gboolean bg_set = FALSE;
          GdkRGBA rgba;

          g_object_get (style,
                        "background", &bg,
                        "background-set", &bg_set,
                        NULL);

          if (bg_set && bg != NULL && gdk_rgba_parse (&rgba, bg))
            {
              double lum = (0.2126 * rgba.red) +
                           (0.7152 * rgba.green) +
                           (0.0722 * rgba.blue);
              return lum < 0.5;
            }
        }
    }

  return adw_style_manager_get_dark (adw_style_manager_get_default ());
}

static void
update_tag_colors (EditorMarkdownStyler *self)
{
  gboolean dark;
  GdkRGBA marker_rgba;
  GdkRGBA quote_rgba;
  GdkRGBA link_rgba;
  GdkRGBA code_bg_rgba;

  if (self->tag_marker == NULL)
    return;

  dark = is_dark_scheme (self);

  if (dark)
    {
      gdk_rgba_parse (&marker_rgba, "#6e7178");
      gdk_rgba_parse (&quote_rgba, "#a9acb3");
      gdk_rgba_parse (&link_rgba, "#78aeed");
      gdk_rgba_parse (&code_bg_rgba, "rgba(255, 255, 255, 0.08)");
    }
  else
    {
      gdk_rgba_parse (&marker_rgba, "#9a9a9a");
      gdk_rgba_parse (&quote_rgba, "#666666");
      gdk_rgba_parse (&link_rgba, "#1c71d8");
      gdk_rgba_parse (&code_bg_rgba, "rgba(0, 0, 0, 0.055)");
    }

  g_object_set (self->tag_marker, "foreground-rgba", &marker_rgba, NULL);
  g_object_set (self->tag_hr, "foreground-rgba", &marker_rgba, NULL);
  g_object_set (self->tag_quote, "foreground-rgba", &quote_rgba, NULL);
  g_object_set (self->tag_link, "foreground-rgba", &link_rgba, NULL);
  g_object_set (self->tag_code, "background-rgba", &code_bg_rgba, NULL);
  g_object_set (self->tag_code_block, "background-rgba", &code_bg_rgba, NULL);
}

static GtkTextTag *
create_tag (GtkTextBuffer *buffer,
            const char    *name,
            const char    *first_prop,
            ...)
{
  GtkTextTagTable *table;
  GtkTextTag *tag;
  va_list args;

  table = gtk_text_buffer_get_tag_table (buffer);
  tag = gtk_text_tag_table_lookup (table, name);

  if (tag == NULL)
    {
      tag = gtk_text_tag_new (name);
      gtk_text_tag_table_add (table, tag);
      g_object_unref (tag);
    }

  if (first_prop != NULL)
    {
      va_start (args, first_prop);
      g_object_set_valist (G_OBJECT (tag), first_prop, args);
      va_end (args);
    }

  return tag;
}

static void
ensure_tags (EditorMarkdownStyler *self)
{
  static const double heading_scales[NUM_HEADING_LEVELS] = {
    1.85, 1.50, 1.28, 1.15, 1.05, 1.00
  };
  static const int heading_above[NUM_HEADING_LEVELS] = {
    14, 12, 10, 8, 6, 4
  };
  static const int heading_below[NUM_HEADING_LEVELS] = {
    8, 6, 4, 4, 2, 2
  };
  GtkTextBuffer *buffer;
  GtkTextTagTable *table;
  int top_prio;

  if (self->tag_marker != NULL || self->document == NULL)
    return;

  buffer = GTK_TEXT_BUFFER (self->document);
  table = gtk_text_buffer_get_tag_table (buffer);

  self->tag_quote = create_tag (buffer, "livretext-md-quote",
                                "left-margin", 24,
                                NULL);
  self->tag_list = create_tag (buffer, "livretext-md-list",
                               "indent", -14,
                               "left-margin", 22,
                               NULL);
  self->tag_hr = create_tag (buffer, "livretext-md-hr",
                             NULL);
  self->tag_code_block = create_tag (buffer, "livretext-md-code-block",
                                     "family", "monospace",
                                     "scale", 0.92,
                                     "paragraph-background-set", FALSE,
                                     NULL);

  for (int i = 0; i < NUM_HEADING_LEVELS; i++)
    {
      g_autofree char *name = g_strdup_printf ("livretext-md-h%d", i + 1);
      self->tag_heading[i] = create_tag (buffer, name,
                                         "weight", PANGO_WEIGHT_BOLD,
                                         "scale", heading_scales[i],
                                         "pixels-above-lines", heading_above[i],
                                         "pixels-below-lines", heading_below[i],
                                         NULL);
    }

  self->tag_bold = create_tag (buffer, "livretext-md-bold",
                               "weight", PANGO_WEIGHT_BOLD,
                               NULL);
  self->tag_italic = create_tag (buffer, "livretext-md-italic",
                                 "style", PANGO_STYLE_ITALIC,
                                 NULL);
  self->tag_bold_italic = create_tag (buffer, "livretext-md-bold-italic",
                                      "weight", PANGO_WEIGHT_BOLD,
                                      "style", PANGO_STYLE_ITALIC,
                                      NULL);
  self->tag_strike = create_tag (buffer, "livretext-md-strike",
                                 "strikethrough", TRUE,
                                 NULL);
  self->tag_link = create_tag (buffer, "livretext-md-link",
                               "underline", PANGO_UNDERLINE_SINGLE,
                               NULL);
  self->tag_code = create_tag (buffer, "livretext-md-code",
                               "family", "monospace",
                               "scale", 0.92,
                               NULL);
  self->tag_marker = create_tag (buffer, "livretext-md-marker",
                                 "weight", PANGO_WEIGHT_NORMAL,
                                 "style", PANGO_STYLE_NORMAL,
                                 "underline", PANGO_UNDERLINE_NONE,
                                 "strikethrough", FALSE,
                                 NULL);

  /* Ensure marker and code tags always override headings/emphasis */
  top_prio = gtk_text_tag_table_get_size (table) - 1;
  gtk_text_tag_set_priority (self->tag_marker, top_prio);
  if (top_prio > 0)
    gtk_text_tag_set_priority (self->tag_code, top_prio - 1);

  update_tag_colors (self);
}

static void
clear_all_tags (EditorMarkdownStyler *self)
{
  GtkTextBuffer *buffer;
  GtkTextIter start;
  GtkTextIter end;

  if (self->document == NULL || self->tag_marker == NULL)
    return;

  buffer = GTK_TEXT_BUFFER (self->document);
  gtk_text_buffer_get_bounds (buffer, &start, &end);

  gtk_text_buffer_remove_tag (buffer, self->tag_quote, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_list, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_hr, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_code_block, &start, &end);
  for (int i = 0; i < NUM_HEADING_LEVELS; i++)
    gtk_text_buffer_remove_tag (buffer, self->tag_heading[i], &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_bold, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_italic, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_bold_italic, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_strike, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_link, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_code, &start, &end);
  gtk_text_buffer_remove_tag (buffer, self->tag_marker, &start, &end);
}

static void
apply_tag_byte_range (GtkTextBuffer *buffer,
                      GtkTextTag    *tag,
                      int            line,
                      const char    *line_text,
                      gsize          byte_start,
                      gsize          byte_end)
{
  GtkTextIter s;
  GtkTextIter e;
  int char_start;
  int char_end;

  if (byte_end <= byte_start)
    return;

  char_start = (int)g_utf8_pointer_to_offset (line_text, line_text + byte_start);
  char_end = (int)g_utf8_pointer_to_offset (line_text, line_text + byte_end);

  gtk_text_buffer_get_iter_at_line_offset (buffer, &s, line, char_start);
  gtk_text_buffer_get_iter_at_line_offset (buffer, &e, line, char_end);
  gtk_text_buffer_apply_tag (buffer, tag, &s, &e);
}

static gboolean
is_word_char (const char *p)
{
  return g_unichar_isalnum (g_utf8_get_char (p));
}

static gboolean
is_horizontal_rule (const char *p,
                    gsize       len)
{
  char ch = 0;
  gsize count = 0;
  gsize i = 0;

  while (i < len && (p[i] == ' ' || p[i] == '\t'))
    i++;

  if (i >= len || (p[i] != '-' && p[i] != '*' && p[i] != '_'))
    return FALSE;

  ch = p[i];
  for (; i < len; i++)
    {
      if (p[i] == ch)
        count++;
      else if (p[i] != ' ' && p[i] != '\t')
        return FALSE;
    }

  return count >= 3;
}

static gboolean
check_fence (const char *line_text,
             gsize       len,
             char       *out_char,
             gsize      *out_len)
{
  gsize i = 0;
  gsize spaces = 0;
  gsize count = 0;
  char ch;

  while (i < len && line_text[i] == ' ' && spaces < 4)
    {
      i++;
      spaces++;
    }

  if (spaces >= 4 || i >= len)
    return FALSE;

  ch = line_text[i];
  if (ch != '`' && ch != '~')
    return FALSE;

  while (i < len && line_text[i] == ch)
    {
      count++;
      i++;
    }

  if (count < 3)
    return FALSE;

  *out_char = ch;
  *out_len = count;
  return TRUE;
}

static gsize
find_closing_delim (const char *text,
                    gsize       start,
                    gsize       len,
                    const char *delim,
                    gsize       delim_len,
                    gboolean    require_word_boundary)
{
  gsize i = start;

  while (i + delim_len <= len)
    {
      if (text[i] == '\\' && i + 1 < len)
        {
          i += 2;
          continue;
        }

      if (memcmp (text + i, delim, delim_len) == 0)
        {
          /* Do not match whitespace directly before closing delimiter */
          if (i > start && text[i - 1] != ' ' && text[i - 1] != '\t')
            {
              if (require_word_boundary &&
                  i + delim_len < len &&
                  is_word_char (text + i + delim_len))
                {
                  i++;
                  continue;
                }

              return i;
            }
        }

      i++;
    }

  return G_MAXSIZE;
}

static void
style_inline_span (EditorMarkdownStyler *self,
                   GtkTextBuffer        *buffer,
                   int                   line,
                   const char           *line_text,
                   gsize                 start,
                   gsize                 end)
{
  gsize i = start;

  while (i < end)
    {
      char c = line_text[i];

      /* Skip backslash escapes */
      if (c == '\\' && i + 1 < end)
        {
          i += 2;
          continue;
        }

      /* Inline code span: `code` or ``code`` */
      if (c == '`')
        {
          gsize tick_len = 0;
          gsize j;

          while (i + tick_len < end && line_text[i + tick_len] == '`')
            tick_len++;

          j = i + tick_len;
          while (j + tick_len <= end)
            {
              if (line_text[j] == '`')
                {
                  gsize close_len = 0;

                  while (j + close_len < end && line_text[j + close_len] == '`')
                    close_len++;

                  if (close_len == tick_len)
                    {
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, i + tick_len);
                      apply_tag_byte_range (buffer, self->tag_code, line, line_text, i + tick_len, j);
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, j, j + tick_len);
                      i = j + tick_len;
                      goto next_char;
                    }

                  j += close_len;
                  continue;
                }
              j++;
            }

          i += tick_len;
          continue;
        }

      /* Image ![alt](url) or Link [text](url) — keep raw syntax, dim markers */
      if ((c == '!' && i + 1 < end && line_text[i + 1] == '[') || c == '[')
        {
          gboolean is_image = (c == '!');
          gsize bracket_open = is_image ? i + 1 : i;
          gsize bracket_close = bracket_open + 1;

          while (bracket_close < end && line_text[bracket_close] != ']')
            {
              if (line_text[bracket_close] == '\\' && bracket_close + 1 < end)
                bracket_close += 2;
              else
                bracket_close++;
            }

          if (bracket_close + 1 < end &&
              line_text[bracket_close] == ']' &&
              line_text[bracket_close + 1] == '(')
            {
              gsize paren_close = bracket_close + 2;
              int depth = 1;

              while (paren_close < end && depth > 0)
                {
                  if (line_text[paren_close] == '\\' && paren_close + 1 < end)
                    paren_close += 2;
                  else if (line_text[paren_close] == '(')
                    {
                      depth++;
                      paren_close++;
                    }
                  else if (line_text[paren_close] == ')')
                    {
                      depth--;
                      if (depth == 0)
                        break;
                      paren_close++;
                    }
                  else
                    paren_close++;
                }

              if (depth == 0 && paren_close < end)
                {
                  apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, bracket_open + 1);
                  if (!is_image)
                    apply_tag_byte_range (buffer, self->tag_link, line, line_text, bracket_open + 1, bracket_close);
                  apply_tag_byte_range (buffer, self->tag_marker, line, line_text, bracket_close, paren_close + 1);
                  i = paren_close + 1;
                  continue;
                }
            }
        }

      /* Strikethrough: ~~text~~ */
      if (c == '~' && i + 1 < end && line_text[i + 1] == '~')
        {
          if (i + 2 < end && line_text[i + 2] != ' ' && line_text[i + 2] != '\t')
            {
              gsize close_pos = find_closing_delim (line_text, i + 2, end, "~~", 2, FALSE);
              if (close_pos != G_MAXSIZE)
                {
                  apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, i + 2);
                  apply_tag_byte_range (buffer, self->tag_strike, line, line_text, i + 2, close_pos);
                  apply_tag_byte_range (buffer, self->tag_marker, line, line_text, close_pos, close_pos + 2);
                  style_inline_span (self, buffer, line, line_text, i + 2, close_pos);
                  i = close_pos + 2;
                  continue;
                }
            }
        }

      /* Bold+Italic (*** / ___), Bold (** / __), Italic (* / _) */
      if (c == '*' || c == '_')
        {
          gboolean require_boundary = (c == '_');
          gboolean prev_is_word = (i > start) && is_word_char (g_utf8_prev_char (line_text + i));

          if (!(require_boundary && prev_is_word))
            {
              if (i + 2 < end && line_text[i + 1] == c && line_text[i + 2] == c &&
                  (i + 3 < end && line_text[i + 3] != ' ' && line_text[i + 3] != '\t'))
                {
                  const char delim3[4] = { c, c, c, '\0' };
                  gsize close_pos = find_closing_delim (line_text, i + 3, end, delim3, 3, require_boundary);

                  if (close_pos != G_MAXSIZE)
                    {
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, i + 3);
                      apply_tag_byte_range (buffer, self->tag_bold_italic, line, line_text, i + 3, close_pos);
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, close_pos, close_pos + 3);
                      style_inline_span (self, buffer, line, line_text, i + 3, close_pos);
                      i = close_pos + 3;
                      continue;
                    }
                }

              if (i + 1 < end && line_text[i + 1] == c &&
                  (i + 2 < end && line_text[i + 2] != ' ' && line_text[i + 2] != '\t'))
                {
                  const char delim2[3] = { c, c, '\0' };
                  gsize close_pos = find_closing_delim (line_text, i + 2, end, delim2, 2, require_boundary);

                  if (close_pos != G_MAXSIZE)
                    {
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, i + 2);
                      apply_tag_byte_range (buffer, self->tag_bold, line, line_text, i + 2, close_pos);
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, close_pos, close_pos + 2);
                      style_inline_span (self, buffer, line, line_text, i + 2, close_pos);
                      i = close_pos + 2;
                      continue;
                    }
                }

              if (i + 1 < end && line_text[i + 1] != ' ' && line_text[i + 1] != '\t' && line_text[i + 1] != c)
                {
                  const char delim1[2] = { c, '\0' };
                  gsize close_pos = find_closing_delim (line_text, i + 1, end, delim1, 1, require_boundary);

                  if (close_pos != G_MAXSIZE)
                    {
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, i, i + 1);
                      apply_tag_byte_range (buffer, self->tag_italic, line, line_text, i + 1, close_pos);
                      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, close_pos, close_pos + 1);
                      style_inline_span (self, buffer, line, line_text, i + 1, close_pos);
                      i = close_pos + 1;
                      continue;
                    }
                }
            }
        }

      i++;

next_char:
      continue;
    }
}

static void
style_line (EditorMarkdownStyler *self,
            GtkTextBuffer        *buffer,
            int                   line,
            const char           *line_text,
            gboolean             *in_fence,
            char                 *fence_char,
            gsize                *fence_len)
{
  gsize len = strlen (line_text);
  gsize pos = 0;
  char fch = 0;
  gsize flen = 0;

  if (len == 0)
    return;

  /* Fenced code blocks */
  if (check_fence (line_text, len, &fch, &flen))
    {
      if (!(*in_fence))
        {
          *in_fence = TRUE;
          *fence_char = fch;
          *fence_len = flen;
          apply_tag_byte_range (buffer, self->tag_code_block, line, line_text, 0, len);
          apply_tag_byte_range (buffer, self->tag_marker, line, line_text, 0, len);
          return;
        }
      else if (fch == *fence_char && flen >= *fence_len)
        {
          *in_fence = FALSE;
          *fence_char = 0;
          *fence_len = 0;
          apply_tag_byte_range (buffer, self->tag_code_block, line, line_text, 0, len);
          apply_tag_byte_range (buffer, self->tag_marker, line, line_text, 0, len);
          return;
        }
    }

  if (*in_fence)
    {
      apply_tag_byte_range (buffer, self->tag_code_block, line, line_text, 0, len);
      return;
    }

  /* Horizontal rule */
  if (is_horizontal_rule (line_text, len))
    {
      apply_tag_byte_range (buffer, self->tag_hr, line, line_text, 0, len);
      return;
    }

  /* ATX headings: # .. ###### */
  while (pos < len && line_text[pos] == ' ' && pos < 3)
    pos++;

  if (pos < len && line_text[pos] == '#')
    {
      gsize hash_start = pos;
      gsize hashes = 0;

      while (pos < len && line_text[pos] == '#')
        {
          hashes++;
          pos++;
        }

      if (hashes >= 1 && hashes <= NUM_HEADING_LEVELS &&
          (pos == len || line_text[pos] == ' ' || line_text[pos] == '\t'))
        {
          gsize marker_end = pos;

          if (marker_end < len && (line_text[marker_end] == ' ' || line_text[marker_end] == '\t'))
            marker_end++;

          apply_tag_byte_range (buffer, self->tag_heading[hashes - 1], line, line_text, 0, len);
          apply_tag_byte_range (buffer, self->tag_marker, line, line_text, hash_start, marker_end);
          style_inline_span (self, buffer, line, line_text, marker_end, len);
          return;
        }
    }

  /* Blockquotes: > (possibly nested or indented) */
  pos = 0;
  while (pos < len && (line_text[pos] == ' ' || line_text[pos] == '\t'))
    pos++;

  if (pos < len && line_text[pos] == '>')
    {
      gsize quote_marker_end = pos;

      while (quote_marker_end < len)
        {
          if (line_text[quote_marker_end] == '>')
            {
              quote_marker_end++;
              if (quote_marker_end < len && line_text[quote_marker_end] == ' ')
                quote_marker_end++;
            }
          else
            break;
        }

      apply_tag_byte_range (buffer, self->tag_quote, line, line_text, 0, len);
      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, pos, quote_marker_end);
      style_inline_span (self, buffer, line, line_text, quote_marker_end, len);
      return;
    }

  /* Unordered lists (-, *, +) and task lists (- [ ] / - [x]) */
  if (pos + 1 < len &&
      (line_text[pos] == '-' || line_text[pos] == '*' || line_text[pos] == '+') &&
      (line_text[pos + 1] == ' ' || line_text[pos + 1] == '\t'))
    {
      gsize marker_end = pos + 2;

      /* Task list checkbox */
      if (marker_end + 3 <= len &&
          line_text[marker_end] == '[' &&
          (line_text[marker_end + 1] == ' ' ||
           line_text[marker_end + 1] == 'x' ||
           line_text[marker_end + 1] == 'X') &&
          line_text[marker_end + 2] == ']' &&
          (marker_end + 3 == len || line_text[marker_end + 3] == ' '))
        {
          marker_end += 3;
          if (marker_end < len && line_text[marker_end] == ' ')
            marker_end++;
        }

      apply_tag_byte_range (buffer, self->tag_list, line, line_text, 0, len);
      apply_tag_byte_range (buffer, self->tag_marker, line, line_text, pos, marker_end);
      style_inline_span (self, buffer, line, line_text, marker_end, len);
      return;
    }

  /* Ordered lists: 1. or 1) */
  if (pos < len && g_ascii_isdigit (line_text[pos]))
    {
      gsize num_end = pos;

      while (num_end < len && g_ascii_isdigit (line_text[num_end]))
        num_end++;

      if (num_end + 1 < len &&
          (line_text[num_end] == '.' || line_text[num_end] == ')') &&
          (line_text[num_end + 1] == ' ' || line_text[num_end + 1] == '\t'))
        {
          gsize marker_end = num_end + 2;

          apply_tag_byte_range (buffer, self->tag_list, line, line_text, 0, len);
          apply_tag_byte_range (buffer, self->tag_marker, line, line_text, pos, marker_end);
          style_inline_span (self, buffer, line, line_text, marker_end, len);
          return;
        }
    }

  /* Normal paragraph line */
  style_inline_span (self, buffer, line, line_text, 0, len);
}

static void
restyle_buffer (EditorMarkdownStyler *self)
{
  GtkTextBuffer *buffer;
  GtkTextIter line_start;
  GtkTextIter line_end;
  gboolean in_fence = FALSE;
  char fence_char = 0;
  gsize fence_len = 0;
  int line = 0;
  int n_lines;

  if (!self->active || self->document == NULL)
    return;

  if (_editor_document_get_loading (self->document))
    return;

  buffer = GTK_TEXT_BUFFER (self->document);

  if (gtk_text_buffer_get_char_count (buffer) > MAX_MARKDOWN_CHARS)
    {
      clear_all_tags (self);
      return;
    }

  ensure_tags (self);
  clear_all_tags (self);

  n_lines = gtk_text_buffer_get_line_count (buffer);
  for (line = 0; line < n_lines; line++)
    {
      g_autofree char *text = NULL;

      gtk_text_buffer_get_iter_at_line (buffer, &line_start, line);
      line_end = line_start;
      if (!gtk_text_iter_ends_line (&line_end))
        gtk_text_iter_forward_to_line_end (&line_end);

      text = gtk_text_buffer_get_text (buffer, &line_start, &line_end, FALSE);
      style_line (self, buffer, line, text, &in_fence, &fence_char, &fence_len);
    }
}

static gboolean
idle_restyle_cb (gpointer user_data)
{
  EditorMarkdownStyler *self = user_data;

  g_assert (EDITOR_IS_MARKDOWN_STYLER (self));

  self->idle_source = 0;
  restyle_buffer (self);

  return G_SOURCE_REMOVE;
}

static void
queue_restyle (EditorMarkdownStyler *self)
{
  if (!self->active || self->idle_source != 0)
    return;

  self->idle_source = g_idle_add_full (G_PRIORITY_LOW, idle_restyle_cb, self, NULL);
}

static void
on_document_changed_cb (EditorMarkdownStyler *self)
{
  queue_restyle (self);
}

static void
on_theme_changed_cb (EditorMarkdownStyler *self)
{
  update_tag_colors (self);
  if (self->active)
    queue_restyle (self);
}

static void
editor_markdown_styler_dispose (GObject *object)
{
  EditorMarkdownStyler *self = EDITOR_MARKDOWN_STYLER (object);

  g_clear_handle_id (&self->idle_source, g_source_remove);

  if (self->document != NULL)
    {
      clear_all_tags (self);
      g_clear_signal_handler (&self->changed_handler, self->document);
      g_clear_signal_handler (&self->scheme_handler, self->document);
      g_clear_object (&self->document);
    }

  g_clear_signal_handler (&self->dark_handler, adw_style_manager_get_default ());

  G_OBJECT_CLASS (editor_markdown_styler_parent_class)->dispose (object);
}

static void
editor_markdown_styler_class_init (EditorMarkdownStylerClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = editor_markdown_styler_dispose;
}

static void
editor_markdown_styler_init (EditorMarkdownStyler *self)
{
  self->dark_handler =
    g_signal_connect_swapped (adw_style_manager_get_default (),
                              "notify::dark",
                              G_CALLBACK (on_theme_changed_cb),
                              self);
}

EditorMarkdownStyler *
editor_markdown_styler_new (EditorDocument *document)
{
  EditorMarkdownStyler *self;

  g_return_val_if_fail (EDITOR_IS_DOCUMENT (document), NULL);

  self = g_object_new (EDITOR_TYPE_MARKDOWN_STYLER, NULL);
  self->document = g_object_ref (document);

  self->changed_handler =
    g_signal_connect_swapped (document,
                              "changed",
                              G_CALLBACK (on_document_changed_cb),
                              self);
  self->scheme_handler =
    g_signal_connect_swapped (document,
                              "notify::style-scheme",
                              G_CALLBACK (on_theme_changed_cb),
                              self);

  return self;
}

gboolean
editor_markdown_styler_get_active (EditorMarkdownStyler *self)
{
  g_return_val_if_fail (EDITOR_IS_MARKDOWN_STYLER (self), FALSE);

  return self->active;
}

void
editor_markdown_styler_set_active (EditorMarkdownStyler *self,
                                   gboolean              active)
{
  g_return_if_fail (EDITOR_IS_MARKDOWN_STYLER (self));

  active = !!active;

  if (self->active == active)
    return;

  self->active = active;
  g_clear_handle_id (&self->idle_source, g_source_remove);

  if (active)
    restyle_buffer (self);
  else
    clear_all_tags (self);
}

gboolean
editor_markdown_styler_is_markdown (GtkSourceLanguage *language)
{
  const char *id;

  if (language == NULL)
    return FALSE;

  id = gtk_source_language_get_id (language);

  return g_strcmp0 (id, "markdown") == 0 ||
         g_strcmp0 (id, "gfm") == 0;
}
