#include "MousePicking.h"

void MousePicking::Reset()
{
	// x = 0U;
	// pickingY = 0U;
	doPicking = false;
}

// void MousePicking::StartPicking(unsigned int x, unsigned int y)
 void MousePicking::StartPicking()
{
	// std::cout << __PRETTY_FUNCTION__ << "(" << x << "," << y << ")" << std::endl;
	// pickingX = x;
	// pickingY = y;
	doPicking = true;
}

void MousePicking::SetCoords(unsigned int x, unsigned int y)
{
	this->x = x;
	this->y = y;
}

// bool MousePicking::CanPick(bool leftMouseButton, unsigned int x, unsigned int y) const
// {
// 	return (!leftMouseButton && x == pickingX && y == pickingY);
// }

// void MousePicking::Pick()
// {
// 	// doPicking = true;
// }

bool MousePicking::Picking() const
{
	return doPicking;
}

// bool MousePicking::MouseMoved(bool leftMouseButton, unsigned int x, unsigned int y) const
// {
// 	return (leftMouseButton && (x != pickingX || y != pickingY));
// }

bool MousePicking::MouseMoved() const
{
	return x!=pickX || y!=pickY;
}