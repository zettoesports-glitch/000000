#include <winsock2.h>
#include <windows.h>
#include <iostream>

#include "ElionGameServer.h"

#pragma comment(lib, "ws2_32.lib")

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	WSADATA wsaData;
	if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0)
	{
		std::cout << "WSAStartup failed" << std::endl;
		return 1;
	}

	ElionGameServer server;
	if (server.Start(30000))
	{
		std::cout << "Elion GameServer adapter running. Press Ctrl+C to stop." << std::endl;
		server.AcceptClients();
	}
	else
	{
		std::cout << "Failed to start server" << std::endl;
	}

	WSACleanup();
	return 0;
}