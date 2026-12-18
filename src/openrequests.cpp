#include "openrequests.h"

#include <QJSEngine>

OpenRequests *OpenRequests::create(QQmlEngine *, QJSEngine *)
{
    OpenRequests *requests = instance();
    QJSEngine::setObjectOwnership(requests, QJSEngine::CppOwnership);
    return requests;
}
