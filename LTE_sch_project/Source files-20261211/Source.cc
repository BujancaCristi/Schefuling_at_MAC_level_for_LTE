//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#include "Source.h"

Define_Module(Source);

Source::Source()
{
    sendMessageEvent = nullptr;
    sendingTime = 0.0;
    nrPackets = 1;
    packetLength = 1;
    useNetworkLoad = true;
}

Source::~Source()
{
    cancelAndDelete(sendMessageEvent);
}

void Source::initialize()
{
    useNetworkLoad = par("useNetworkLoad").boolValue();
    nrPackets = par("nrPackets").intValue();
    packetLength = par("packetLength").intValue();

    if (nrPackets <= 0 || packetLength <= 0) {
        throw cRuntimeError("Source: nrPackets (%d) and packetLength (%d) must be > 0", nrPackets, packetLength);
    }

    if (useNetworkLoad) {
        int nrUsers = getAncestorPar("usersCount").intValue();
        int nrChannels = getAncestorPar("nrOfChannels").intValue();
        double netwLoad = getAncestorPar("networkLoad").doubleValue();
        double schedulingCycle = getAncestorPar("schedulingPeriod").doubleValue();

        if (nrUsers <= 0 || nrChannels <= 0 || netwLoad <= 0.0 || schedulingCycle <= 0.0) {
            throw cRuntimeError("Source: invalid network parameters (usersCount=%d, nrOfChannels=%d, networkLoad=%g, schedulingPeriod=%g)",
                                nrUsers, nrChannels, netwLoad, schedulingCycle);
        }

        sendingTime = (static_cast<double>(nrUsers) * nrPackets * packetLength * schedulingCycle) /
                      (netwLoad * nrChannels);
    } else {
        sendingTime = par("sendIaTime").doubleValue();
        if (sendingTime <= 0.0) {
            throw cRuntimeError("Source: sendIaTime (%g) must be > 0", sendingTime);
        }
    }

    sendMessageEvent = new cMessage("sendMessageEvent");
    scheduleAt(simTime() + exponential(sendingTime), sendMessageEvent);
}

void Source::handleMessage(cMessage *msg)


{
    ASSERT(msg == sendMessageEvent);
    for (int j = 0; j < nrPackets; j++) {
        cMessage *job = new cMessage("job");
        //the "job" message can have a parameter PacketLength !
        send(job, "txPackets");
    }

   // if(simTime() >= MAX_SiM) endSimulation();
    //MAX_SiM se pune in ini si citeste de acolo si trebuie sa fie de cel putin 1000 de ori mai mare
    // decat sendingTime pt netwload 80% (ideal de 10 mii de ori mai mare)


    //scheduleAt(simTime()+ exponential(sendingTime));

    // sendingTime = function(network load)

    /*netwload = data_generated/ transfer_rate
     *
     * data_generated = nrUsers* nrPackets *PacketLength / sendingTime
     * PacketLength = 1
     *
     * transfer_rate = nr_of_channels/schedulingCycle ;
     * schedulingCycle = 1 ms
     *
     * netwload = (nrUsers*nrPackets*PacketLength*schedulingCycle)/(sendingTime*nr_of_channels)
     *
     *sendingTime =  (nrUsers*nrPackets*PacketLength*schedulingCycle)/(netwload*nr_of_channels)
     *
     * */


    scheduleAt(simTime()+ exponential(sendingTime), sendMessageEvent);

    //scheduleAt(simTime()+par("sendIaTime").doubleValue(), sendMessageEvent);
}


/*
void Source::initialize()
{
    // TODO - Generated method body
}

void Source::handleMessage(cMessage *msg)
{
    // TODO - Generated method body
}
*/
