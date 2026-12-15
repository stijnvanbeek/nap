/* This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */

#include <ip/PacketListener.h>
#include <osc/OscReceivedElements.h>
#include <osc/OscPrintReceivedElements.h>
#include <ip/UdpSocket.h>

// External Includes
#include <nap/core.h>
#include <nap/resourcemanager.h>
#include <nap/logger.h>
#include <iostream>
#include <utility/stringutils.h>

// Local Includes
#include "oscservice.h"
#include "oscreceiver.h"
#include "oscinputcomponent.h"

#include <ControlService.h>

RTTI_BEGIN_CLASS_NO_DEFAULT_CONSTRUCTOR(nap::OSCService)
	RTTI_CONSTRUCTOR(nap::ServiceConfiguration*)
RTTI_END_CLASS

namespace nap
{
	OSCService::OSCService(ServiceConfiguration* configuration) :
		Service(configuration)
	{
	}

	OSCService::~OSCService()
	{ }


	bool OSCService::init(nap::utility::ErrorState& errorState)
	{
        auto controlService = getCore().getService<ControlService>();
        if (controlService != nullptr)
            setControlThread(controlService->getControlThread());

		return true;
	}


    void OSCService::getDependentServices(std::vector<rtti::TypeInfo> &serviceTypes)
    {
        serviceTypes.emplace_back(RTTI_OF(ControlService));
    }


    void OSCService::update(double deltaTime)
	{
		if (mControlThread == nullptr)
			process(deltaTime);

		// Forward unhandled messages
		std::string unhandledMessage;
		while (mUnhandledMessages.try_dequeue(unhandledMessage))
			unhandledMessageReceived.trigger(unhandledMessage);
	}


    void OSCService::preShutdown()
    {
        removeControlThread();
    }


    void OSCService::process(double deltaTime)
	{
		std::queue<OSCEventPtr> events;

		// Forward every event to every input component of interest
		for (auto& receiver : mReceivers)
		{
			receiver->consumeEvents(events);

			// Keep forwarding events until the queue runs out
			while (!(events.empty()))
			{
				OSCEvent& osc_event = *(events.front());
				bool handled = false;

				for (const auto& input_comp : mInputs)
				{
					// Empty (no specified address) always receives the message
					if (input_comp->mAddressFilter.empty())
					{
						input_comp->trigger(osc_event);
						handled = true;
					}
					else {
						// Try to match the address
						for (const auto& address : input_comp->mAddressFilter)
							if (nap::utility::startsWith(osc_event.getAddress(), address))
							{
								input_comp->trigger(osc_event);
								handled = true;
								break;
							}
					}
				}

				// Dispatch unhandled messages to the main thread as string
				if (!handled)
				{
					auto message = osc_event.getAddress();
					for (auto it : osc_event.getArguments())
						message.append(" " + it->toString());
					mUnhandledMessages.enqueue(message);
				}

				// Remove handled OSC event from the event queue
				events.pop();
			}
		}
	}


	void OSCService::setControlThread(ControlThread& controlThread)
	{
		mControlThread = &controlThread;
		mControlThread->connectPeriodicTask(mProcessSlot);
	}


	void OSCService::removeControlThread()
	{
		mControlThread->disconnectPeriodicTask(mProcessSlot);
		mControlThread = nullptr;
	}


	void OSCService::registerObjectCreators(rtti::Factory& factory)
	{
		factory.addObjectCreator(std::make_unique<OSCReceiverObjectCreator>(*this));
	}


	void OSCService::registerReceiver(OSCReceiver& receiver)
	{
		auto receiverPtr = &receiver;
		if (mControlThread != nullptr)
			mControlThread->enqueue([&, receiverPtr](){ mReceivers.emplace_back(receiverPtr); });
		else
			mReceivers.emplace_back(receiverPtr);
	}


	void OSCService::removeReceiver(OSCReceiver& receiver)
	{
		auto receiverPtr = &receiver;
		auto removeReceiverFunction = [&, receiverPtr](){
		  auto found_it = std::find_if(mReceivers.begin(), mReceivers.end(), [&](const auto& it)
		  {
			return it == receiverPtr;
		  });
		  assert(found_it != mReceivers.end());
		  mReceivers.erase(found_it);
		};

		if (mControlThread != nullptr)
			mControlThread->enqueue(removeReceiverFunction);
		else
			removeReceiverFunction();
	}


	void OSCService::registerInputComponent(OSCInputComponentInstance& input)
	{
		auto inputPtr = &input;
		if (mControlThread != nullptr)
			mControlThread->enqueue([&, inputPtr](){ mInputs.emplace_back(inputPtr); });
		else
			mInputs.emplace_back(inputPtr);
	}


	void OSCService::removeInputComponent(OSCInputComponentInstance& input)
	{
		auto inputPtr = &input;
		auto removeInputFunction = [&, inputPtr](){
		  auto found_it = std::find_if(mInputs.begin(), mInputs.end(), [&](const auto& it)
		  {
			return it == inputPtr;
		  });
		  assert(found_it != mInputs.end());
		  mInputs.erase(found_it);
		};

		if (mControlThread != nullptr)
			mControlThread->enqueue(removeInputFunction);
		else
			removeInputFunction();
	}


}
