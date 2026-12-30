#include "NoteGrid.h"

namespace strata
{

NoteGrid::NoteGrid (Song& s) : song(s)
{
    setOpaque (true);
}

void NoteGrid::setTheme (const Theme& newTheme)
{
    theme = newTheme;
    repaint();
}

}
