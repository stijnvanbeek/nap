/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#pragma once

// Nap includes
#include <nap/service.h>
#include <apiservice.h>
#include <websocketservice.h>

namespace nap 
{   
	// Forward Declares
	class APIWebSocketServer;

    /**
     * Main interface for processing api web socket events in NAP.
	 * The service depends on both the nap::APIService and nap::WebSocketService.
     */
    class NAPAPI APIWebSocketService : public nap::Service
    {
        RTTI_ENABLE(nap::Service)
    public:
		// Constructor
		APIWebSocketService(ServiceConfiguration* configuration);

        // Initialization
        virtual bool init(nap::utility::ErrorState& errorState) override;

		/**
		 * @return the api service
		 */
		APIService& getAPIService();

		/**
		 * @return const ref to the api service
		 */
		const APIService& getAPIService() const;

		/**
		 * @return the web-socket service
		 */
		WebSocketService& getWebSocketService();

		/**
		 * @return const ref to the web-socket service
		 */
		const WebSocketService& getWebSocketService() const;

		/**
		 * Registers an api web-socket server with this service, so that its endpoint can be
		 * stopped when the service is about to shut down. Called by the server on construction.
		 * @param server the api web-socket server to register.
		 */
		void registerServer(APIWebSocketServer& server);

		/**
		 * Removes a registered api web-socket server from this service.
		 * Called by the server on destruction.
		 * @param server the api web-socket server to remove.
		 */
		void removeServer(APIWebSocketServer& server);

	protected:
		/**
		 * Registers all objects that need a specific way of construction.
		 * @param factory the factory to register the object creators with.
		 */
		virtual void registerObjectCreators(rtti::Factory& factory) override;

		/**
		 * This service depends on the api and web socket service
		 */
		virtual void getDependentServices(std::vector<rtti::TypeInfo>& dependencies) override;

		/**
		 * Stops the endpoint of every registered api web-socket server.
		 * This closes all client connections and waits for the endpoint's background thread to
		 * finish, ensuring no messages are delivered after the resource manager, and with it all
		 * servers, has been destroyed.
		 */
		virtual void preShutdown() override;

		// Creation
		virtual void created() override;

	private:
		APIService* mAPIService = nullptr;
		WebSocketService* mWebSocketService = nullptr;
		std::vector<APIWebSocketServer*> mServers;		///< All registered api web-socket servers
    };
}
