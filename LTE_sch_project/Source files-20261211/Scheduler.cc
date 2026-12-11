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

#include "Scheduler.h"
#include <algorithm>

Define_Module(Scheduler);



Scheduler::Scheduler()
{
    selfMsg = nullptr;
    NrUsers = 0;
    NrOfChannels = 0;
    schedulingPeriod = 0.0;
    totalTtis = 0;
    totalAllocatedPrbs = 0;
}

Scheduler::~Scheduler()
{
    cancelAndDelete(selfMsg);
}


void Scheduler::initialize()
{
    NrUsers = par("gateSize").intValue();
    NrOfChannels = par("nrOfChannels").intValue();
    schedulingPeriod = par("schedulingPeriod").doubleValue();
    algorithm = par("algorithm").stdstringValue();

    if (NrUsers <= 0 || NrOfChannels <= 0 || schedulingPeriod <= 0.0) {
        throw cRuntimeError("Scheduler: invalid parameters (NrUsers=%d, NrOfChannels=%d, schedulingPeriod=%g)",
                            NrUsers, NrOfChannels, schedulingPeriod);
    }

    q.assign(NrUsers, 0);
    NrBlocks.assign(NrUsers, 0);
    totalTtis = 0;
    totalAllocatedPrbs = 0;

    selfMsg = new cMessage("selfMsg");
    scheduleAt(simTime() + schedulingPeriod, selfMsg);
}

void Scheduler::runFixedAllocation()
{
    int fixedPerUser = NrOfChannels / NrUsers;
    for (int i = 0; i < NrUsers; i++) {
        NrBlocks[i] = (q[i] > 0) ? std::min(fixedPerUser, q[i]) : 0;
    }
}

void Scheduler::handleMessage(cMessage *msg)
{
    if (msg == selfMsg) {
        std::fill(NrBlocks.begin(), NrBlocks.end(), 0);

        if (algorithm == "FIXED") {
            runFixedAllocation();
        } else {
            throw cRuntimeError("Unknown scheduling algorithm: %s", algorithm.c_str());
        }

        totalTtis++;

        for (int i = 0; i < NrUsers; i++) {
            if (NrBlocks[i] > 0) {
                totalAllocatedPrbs += NrBlocks[i];
                cMessage *cmd = new cMessage("cmd");
                cmd->addPar("nrBlocks");
                cmd->par("nrBlocks").setLongValue(NrBlocks[i]);
                send(cmd, "txScheduling", i);
            }
        }

        scheduleAt(simTime() + schedulingPeriod, selfMsg);
    } else {
        int userIdx = msg->getArrivalGate()->getIndex();
        if (userIdx >= 0 && userIdx < NrUsers) {
            q[userIdx] = static_cast<int>(msg->par("ql_info").longValue());
            EV << "Update: q[" << userIdx << "]= " << q[userIdx] << endl;
        }
        delete msg;
    }
}

void Scheduler::finish()
{
    recordScalar("totalTtis", totalTtis);
    recordScalar("totalAllocatedPrbs", totalAllocatedPrbs);
    double utilization = (totalTtis > 0 && NrOfChannels > 0)
        ? static_cast<double>(totalAllocatedPrbs) / (static_cast<double>(totalTtis) * NrOfChannels)
        : 0.0;
    recordScalar("prbUtilization", utilization);
}
