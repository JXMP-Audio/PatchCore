/*
 * PatchCore addition to DPF
 * SPDX-License-Identifier: ISC
 *
 * Endless dragging: the pointer is hidden and put back after each move, and only the way it went counts, so the edge of
 * the screen does not stop a knob. This is the arithmetic, without any window system (tests/test_pointer_lock.cpp).
 */

#ifndef DGL_POINTER_LOCK_HPP_INCLUDED
#define DGL_POINTER_LOCK_HPP_INCLUDED

struct PointerLock {
    /** Where the drag began; the pointer is put back here */
    double anchorX, anchorY;

    PointerLock() : anchorX(0.0), anchorY(0.0), lastX(0.0), lastY(0.0), onTheWay(false) {}

    void start(const double x, const double y)
    {
        anchorX = lastX = x;
        anchorY = lastY = y;
        onTheWay = false;
    }

    /** The pointer is seen at x, y: the way it went. True = put it back to the anchor now. */
    bool motion(const double x, const double y, double& dx, double& dy)
    {
        // X11 reports our own warp as a move, in order with those of the hand: it is not part of the way
        const bool back = onTheWay && x == anchorX && y == anchorY;
        dx = back ? 0.0 : x - lastX;
        dy = back ? 0.0 : y - lastY;
        lastX = x;
        lastY = y;

        if (back)
            onTheWay = false;
        if (onTheWay || (x == anchorX && y == anchorY))
            return false;
        return onTheWay = true;
    }

    /** For systems that move the pointer at once and only tell where it is, not each step (Windows): it is here now */
    void warped(const double x, const double y)
    {
        lastX = x;
        lastY = y;
        onTheWay = false;
    }

private:
    double lastX, lastY;
    /** A warp was asked for and its event has not come yet */
    bool onTheWay;
};

#endif // DGL_POINTER_LOCK_HPP_INCLUDED
