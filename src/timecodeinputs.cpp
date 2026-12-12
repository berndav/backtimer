#include "timecodeinputs.h"

#include "audioltcinput.h"
#ifdef Q_OS_MACOS
#include "midimtcinput.h"
#endif
#ifdef BACKTIMER_HAVE_DECKLINK
#include "decklinkinput.h"
#endif
#ifdef BACKTIMER_HAVE_AJA
#include "ajainput.h"
#endif

namespace TimecodeInputs {

QList<int> available()
{
    QList<int> types{AudioLtc};
#ifdef Q_OS_MACOS
    types << MidiMtc;
#endif
#ifdef BACKTIMER_HAVE_DECKLINK
    types << DeckLink;
#endif
#ifdef BACKTIMER_HAVE_AJA
    types << Aja;
#endif
    return types;
}

TimecodeInput *create(int type, QObject *parent)
{
    switch (type) {
    case AudioLtc:
        return new AudioLtcInput(parent);
#ifdef Q_OS_MACOS
    case MidiMtc:
        return new MidiMtcInput(parent);
#endif
#ifdef BACKTIMER_HAVE_DECKLINK
    case DeckLink:
        return new DeckLinkInput(parent);
#endif
#ifdef BACKTIMER_HAVE_AJA
    case Aja:
        return new AjaInput(parent);
#endif
    default:
        return nullptr;
    }
}

} // namespace TimecodeInputs
