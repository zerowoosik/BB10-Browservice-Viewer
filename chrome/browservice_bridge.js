(function() {
    "use strict";

    var injectedTabs = {};
    var chromeEdgeInstalled = false;

    var injectionSource = "(" + function() {
        if (window.__bbBrowserviceWheelBridgeInstalled === 2) return;
        window.__bbBrowserviceWheelBridgeInstalled = 2;

        var lastX = 0;
        var lastY = 0;
        var touchStartX = 0;
        var touchStartY = 0;
        var touchActive = false;
        var pendingDelta = 0;
        var pumpTimer = null;
        var deltaScale = 2.0;
        var sendThreshold = 1;
        var maxDeltaPerEvent = 60;
        var pumpInterval = 12;
        var touchStepMode = "";
        var dragThreshold = 10;

        var edgeScrollTimer = null;
        var edgeScrollDirection = 0;
        var edgeScrollDelta = 30;
        var edgeScrollInterval = 24;
        var edgeScrollHoldMs = 220;
        var edgeScrollLastMoveAt = 0;
        var bottomEdgeScrollBand = 28;
        var topEdgeScrollBand = 34;
        var edgePointerSeen = false;
        var lastEdgePointerY = 0;
        var bottomEdgeRepeatCount = 0;
        var topEdgeRepeatCount = 0;
        var lastBottomEdgeRepeatAt = 0;
        var lastTopEdgeRepeatAt = 0;
        var edgeRepeatWindowMs = 180;
        var lastHandledMouseMoveAt = -1;

        function hasBrowserviceEventQueue() {
            return typeof window.putEvent === "function";
        }

        function clamp(value, minValue, maxValue) {
            return Math.max(minValue, Math.min(maxValue, value));
        }

        function viewportWidth() {
            return window.innerWidth ||
                (document.documentElement && document.documentElement.clientWidth) ||
                (document.body && document.body.clientWidth) ||
                1;
        }

        function viewportHeight() {
            return window.innerHeight ||
                (document.documentElement && document.documentElement.clientHeight) ||
                (document.body && document.body.clientHeight) ||
                1;
        }

        function stopEvent(event) {
            if (event.preventDefault) event.preventDefault();
            if (event.stopPropagation) event.stopPropagation();
            event.returnValue = false;
        }

        function sendWheel(x, y, delta) {
            if (!hasBrowserviceEventQueue()) return;

            x = clamp(x | 0, 0, viewportWidth() - 1);
            y = clamp(y | 0, 0, viewportHeight() - 1);
            delta = clamp(delta | 0, -maxDeltaPerEvent, maxDeltaPerEvent);
            if (delta === 0) return;

            if (typeof window.mouseX !== "undefined") window.mouseX = x;
            if (typeof window.mouseY !== "undefined") window.mouseY = y;
            if (typeof window.mouseMoved !== "undefined") window.mouseMoved = true;
            window.putEvent("MWH_" + x + "_" + y + "_" + delta);
        }

        function sendCenterWheel(delta) {
            sendWheel((viewportWidth() / 2) | 0, (viewportHeight() / 2) | 0, delta);
        }

        function scheduleWheelPump() {
            if (pumpTimer !== null) return;
            pumpTimer = setTimeout(pumpWheel, pumpInterval);
        }

        function pumpWheel() {
            var direction;
            var chunk;

            pumpTimer = null;
            if (Math.abs(pendingDelta) < sendThreshold) return;

            direction = pendingDelta < 0 ? -1 : 1;
            chunk = direction * Math.min(Math.abs(pendingDelta), maxDeltaPerEvent);
            pendingDelta -= chunk;
            sendWheel(lastX, lastY, chunk);

            if (touchActive || Math.abs(pendingDelta) >= sendThreshold) {
                scheduleWheelPump();
            }
        }

        function stopEdgeScroll() {
            edgeScrollDirection = 0;
            if (edgeScrollTimer !== null) {
                clearTimeout(edgeScrollTimer);
                edgeScrollTimer = null;
            }
        }

        function scheduleEdgeScroll() {
            if (edgeScrollTimer !== null) return;
            edgeScrollTimer = setTimeout(pumpEdgeScroll, edgeScrollInterval);
        }

        function pumpEdgeScroll() {
            var age;

            edgeScrollTimer = null;
            if (edgeScrollDirection === 0 || touchActive) return;

            age = new Date().getTime() - edgeScrollLastMoveAt;
            if (age > edgeScrollHoldMs) {
                stopEdgeScroll();
                return;
            }

            sendCenterWheel(edgeScrollDirection > 0 ? edgeScrollDelta : -edgeScrollDelta);
            scheduleEdgeScroll();
        }

        function startTopEdgeScroll() {
            if (touchActive) return;
            edgeScrollDirection = 1;
            edgeScrollLastMoveAt = new Date().getTime();
            if (edgeScrollTimer === null) pumpEdgeScroll();
        }

        function startBottomEdgeScroll() {
            if (touchActive) return;
            edgeScrollDirection = -1;
            edgeScrollLastMoveAt = new Date().getTime();
            if (edgeScrollTimer === null) pumpEdgeScroll();
        }

        function updateEdgeScrollFromPointer(x, y) {
            var h = viewportHeight();
            var pointerY;
            var now;
            var movingDown;
            var movingUp;
            var sameBottomEdge;
            var sameTopEdge;

            if (touchActive) {
                stopEdgeScroll();
                edgePointerSeen = false;
                bottomEdgeRepeatCount = 0;
                topEdgeRepeatCount = 0;
                return;
            }

            if (h <= bottomEdgeScrollBand * 2) {
                stopEdgeScroll();
                edgePointerSeen = false;
                bottomEdgeRepeatCount = 0;
                topEdgeRepeatCount = 0;
                return;
            }

            pointerY = clamp(y | 0, 0, Math.max(0, h - 1));
            if (!edgePointerSeen) {
                edgePointerSeen = true;
                lastEdgePointerY = pointerY;
                return;
            }

            movingDown = pointerY > lastEdgePointerY;
            movingUp = pointerY < lastEdgePointerY;
            sameBottomEdge = pointerY === lastEdgePointerY && pointerY >= h - bottomEdgeScrollBand;
            sameTopEdge = pointerY === lastEdgePointerY && pointerY <= topEdgeScrollBand;

            if (pointerY >= h - bottomEdgeScrollBand) {
                topEdgeRepeatCount = 0;
                if (movingDown) {
                    bottomEdgeRepeatCount = 0;
                    startBottomEdgeScroll();
                } else if (sameBottomEdge) {
                    now = new Date().getTime();
                    if (now - lastBottomEdgeRepeatAt > edgeRepeatWindowMs) bottomEdgeRepeatCount = 0;
                    lastBottomEdgeRepeatAt = now;
                    bottomEdgeRepeatCount += 1;
                    if (bottomEdgeRepeatCount >= 2) startBottomEdgeScroll();
                }
            } else if (pointerY <= topEdgeScrollBand) {
                bottomEdgeRepeatCount = 0;
                if (movingUp) {
                    topEdgeRepeatCount = 0;
                    startTopEdgeScroll();
                } else if (sameTopEdge) {
                    now = new Date().getTime();
                    if (now - lastTopEdgeRepeatAt > edgeRepeatWindowMs) topEdgeRepeatCount = 0;
                    lastTopEdgeRepeatAt = now;
                    topEdgeRepeatCount += 1;
                    if (topEdgeRepeatCount >= 2) startTopEdgeScroll();
                }
            } else {
                bottomEdgeRepeatCount = 0;
                topEdgeRepeatCount = 0;
                if (
                    (edgeScrollDirection < 0 && pointerY < h - bottomEdgeScrollBand) ||
                    (edgeScrollDirection > 0 && pointerY > topEdgeScrollBand)
                ) {
                    stopEdgeScroll();
                }
            }

            lastEdgePointerY = pointerY;
        }

        function firstTouch(event) {
            if (!event.touches || event.touches.length !== 1) return null;
            return event.touches[0];
        }

        function handlePointerMove(event) {
            var stamp;

            if (!event) event = window.event;
            if (!event || !hasBrowserviceEventQueue()) return;

            stamp = typeof event.timeStamp === "number" ? event.timeStamp : 0;
            if (stamp !== 0 && stamp === lastHandledMouseMoveAt) return;
            lastHandledMouseMoveAt = stamp;

            updateEdgeScrollFromPointer(event.clientX | 0, event.clientY | 0);
        }

        window.__bbBrowserviceStartTopEdgeScroll = startTopEdgeScroll;
        window.__bbBrowserviceStartBottomEdgeScroll = startBottomEdgeScroll;
        window.__bbBrowserviceStopEdgeScroll = stopEdgeScroll;

        document.addEventListener("mousemove", handlePointerMove, true);

        document.addEventListener("touchstart", function(event) {
            var touch = firstTouch(event);

            stopEdgeScroll();
            if (!touch) {
                touchActive = false;
                return;
            }

            touchActive = true;
            pendingDelta = 0;
            touchStepMode = "";
            lastX = touch.clientX | 0;
            lastY = touch.clientY | 0;
            touchStartX = lastX;
            touchStartY = lastY;
        }, true);

        document.addEventListener("touchmove", function(event) {
            var touch = firstTouch(event);
            var x;
            var y;
            var totalDx;
            var totalDy;
            var dy;

            if (!touchActive || !touch || !hasBrowserviceEventQueue()) return;

            x = touch.clientX | 0;
            y = touch.clientY | 0;
            totalDx = x - touchStartX;
            totalDy = y - touchStartY;
            dy = y - lastY;

            if (
                touchStepMode === "" &&
                (Math.abs(totalDx) >= dragThreshold || Math.abs(totalDy) >= dragThreshold)
            ) {
                touchStepMode = Math.abs(totalDx) > Math.abs(totalDy) * 1.2 ? "drag" : "scroll";
            }

            if (touchStepMode !== "drag") {
                pendingDelta += dy * deltaScale;
                scheduleWheelPump();
                stopEvent(event);
            }

            lastX = x;
            lastY = y;
        }, true);

        document.addEventListener("touchend", function() {
            touchActive = false;
            scheduleWheelPump();
            touchStepMode = "";
        }, true);

        document.addEventListener("touchcancel", function() {
            pendingDelta = 0;
            touchActive = false;
            touchStepMode = "";
        }, true);

        document.addEventListener("mousewheel", function(event) {
            var delta = event.wheelDelta | 0;
            if (!delta) return;
            sendCenterWheel(delta > 0 ? edgeScrollDelta : -edgeScrollDelta);
            stopEvent(event);
        }, true);

        document.addEventListener("wheel", function(event) {
            var delta = 0;
            if (event.deltaY > 0) delta = -edgeScrollDelta;
            if (event.deltaY < 0) delta = edgeScrollDelta;
            if (!delta) return;
            sendCenterWheel(delta);
            stopEvent(event);
        }, true);
    } + ")();";

    function makeChromeEdgeSource(direction) {
        var fn = direction > 0 ?
            "__bbBrowserviceStartTopEdgeScroll" :
            "__bbBrowserviceStartBottomEdgeScroll";

        return "(function(){if(window." + fn + ")window." + fn + "();})();";
    }

    function sendEdgeSignalToSelectedTab(modules, direction) {
        var tab;

        if (!window.qnx || !qnx.callExtensionMethod || !modules || !modules.tabs) {
            return false;
        }

        tab = modules.tabs.getSelected && modules.tabs.getSelected();
        if (!tab || !tab.webviewId) return false;

        qnx.callExtensionMethod(
            "webview.executeJavaScript",
            tab.webviewId,
            makeChromeEdgeSource(direction),
            "NormalWorld"
        );
        return true;
    }

    function installChromeEdgeWheel(modules) {
        var lastY = null;
        var topEdgeSize = 34;
        var bottomEdgeSize = 28;
        var edgeRepeatTimer = null;
        var edgeRepeatDirection = 0;
        var edgeRepeatUntil = 0;
        var edgeRepeatInterval = 80;
        var edgeRepeatBurstMs = 900;
        var topRepeatCount = 0;
        var bottomRepeatCount = 0;
        var lastTopRepeatAt = 0;
        var lastBottomRepeatAt = 0;
        var edgeRepeatWindowMs = 180;

        if (chromeEdgeInstalled) return;
        chromeEdgeInstalled = true;

        function stopRepeat() {
            edgeRepeatDirection = 0;
            edgeRepeatUntil = 0;
            if (edgeRepeatTimer) {
                clearInterval(edgeRepeatTimer);
                edgeRepeatTimer = null;
            }
        }

        function repeatTick() {
            if (!edgeRepeatDirection || Date.now() > edgeRepeatUntil) {
                stopRepeat();
                return;
            }

            sendEdgeSignalToSelectedTab(modules, edgeRepeatDirection);
        }

        function startRepeat(direction) {
            edgeRepeatDirection = direction;
            edgeRepeatUntil = Date.now() + edgeRepeatBurstMs;
            sendEdgeSignalToSelectedTab(modules, direction);

            if (!edgeRepeatTimer) {
                edgeRepeatTimer = setInterval(repeatTick, edgeRepeatInterval);
            }
        }

        document.addEventListener("mousemove", function(event) {
            var y = event.clientY | 0;
            var height = window.innerHeight ||
                document.documentElement.clientHeight ||
                document.body.clientHeight ||
                screen.height ||
                1;
            var dy;
            var now;
            var atTop = y <= topEdgeSize;
            var atBottom = y >= height - bottomEdgeSize - 1;

            if (lastY == null) {
                lastY = y;
                return;
            }

            dy = y - lastY;

            if (atTop) {
                bottomRepeatCount = 0;
                if (dy < 0) {
                    topRepeatCount = 0;
                    startRepeat(1);
                } else if (dy === 0) {
                    now = Date.now();
                    if (now - lastTopRepeatAt > edgeRepeatWindowMs) topRepeatCount = 0;
                    lastTopRepeatAt = now;
                    topRepeatCount += 1;
                    if (topRepeatCount >= 2) startRepeat(1);
                }
            } else if (atBottom) {
                topRepeatCount = 0;
                if (dy > 0) {
                    bottomRepeatCount = 0;
                    startRepeat(-1);
                } else if (dy === 0) {
                    now = Date.now();
                    if (now - lastBottomRepeatAt > edgeRepeatWindowMs) bottomRepeatCount = 0;
                    lastBottomRepeatAt = now;
                    bottomRepeatCount += 1;
                    if (bottomRepeatCount >= 2) startRepeat(-1);
                }
            } else {
                topRepeatCount = 0;
                bottomRepeatCount = 0;
                stopRepeat();
            }

            lastY = y;
        }, true);
    }

    function getModules() {
        if (!window.require) return null;

        try {
            var events = window.require("iris/event");
            var tabs = window.require("iris/tabs/controller");
            if (!events || !tabs) return null;
            return { events: events, tabs: tabs };
        } catch (err) {
            return null;
        }
    }

    function injectTab(tab, force) {
        if (!tab || !tab.webviewId || !window.qnx || !qnx.callExtensionMethod) return;
        if (!force && injectedTabs[tab.webviewId] === tab.url) return;

        injectedTabs[tab.webviewId] = tab.url;
        qnx.callExtensionMethod(
            "webview.executeJavaScript",
            tab.webviewId,
            injectionSource,
            "NormalWorld"
        );
    }

    function injectAll(tabs) {
        var all = tabs.getAll ? tabs.getAll() : [];
        for (var i = 0; i < all.length; ++i) {
            injectTab(all[i], false);
        }
    }

    function install() {
        var modules = getModules();
        if (!modules) {
            setTimeout(install, 250);
            return;
        }

        installChromeEdgeWheel(modules);

        modules.events.on("webpage.load.progress", function(tabId, progress) {
            if (progress >= 5) injectTab(modules.tabs.get(tabId), true);
        });

        modules.events.on("tabs.updated", function(tabId) {
            injectTab(modules.tabs.get(tabId), true);
        });

        setInterval(function() {
            injectAll(modules.tabs);
        }, 1000);
    }

    install();
})();
