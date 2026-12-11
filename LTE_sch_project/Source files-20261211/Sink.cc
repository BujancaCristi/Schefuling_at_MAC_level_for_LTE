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

#include "Sink.h"
#include <string>

Define_Module(Sink);

void Sink::initialize()
{
    nrUsers = par("gateSize").intValue();
    lifetimeSignal = registerSignal("lifetime");
    systemDelayStats.setName("systemDelay");
    userDelayStats.resize(nrUsers);
    for (int i = 0; i < nrUsers; i++) {
        userDelayStats[i].setName(("userDelay_" + std::to_string(i)).c_str());
    }
}

void Sink::handleMessage(cMessage *msg)
{
    simtime_t lifetime = simTime() - msg->getCreationTime();
    double delaySec = lifetime.dbl();
    int userIdx = msg->getArrivalGate()->getIndex();

    EV << "Received " << msg->getName() << " from user[" << userIdx << "], lifetime: " << lifetime << "s" << endl;
    emit(lifetimeSignal, lifetime);
    systemDelayStats.collect(delaySec);
    if (userIdx >= 0 && userIdx < nrUsers) {
        userDelayStats[userIdx].collect(delaySec);
    }

    delete msg;
}

void Sink::finish()
{
    double simDuration = simTime().dbl();
    long sysCount = systemDelayStats.getCount();
    recordScalar("systemPacketsReceived", sysCount);
    recordScalar("systemMeanDelay", sysCount > 0 ? systemDelayStats.getMean() : 0.0);
    recordScalar("systemMinDelay", sysCount > 0 ? systemDelayStats.getMin() : 0.0);
    recordScalar("systemMaxDelay", sysCount > 0 ? systemDelayStats.getMax() : 0.0);
    recordScalar("systemThroughputPktsPerSec", simDuration > 0.0 ? static_cast<double>(sysCount) / simDuration : 0.0);

    for (int i = 0; i < nrUsers; i++) {
        std::string prefix = "user" + std::to_string(i) + "_";
        long count = userDelayStats[i].getCount();
        recordScalar((prefix + "packetsReceived").c_str(), count);
        recordScalar((prefix + "meanDelay").c_str(), count > 0 ? userDelayStats[i].getMean() : 0.0);
        recordScalar((prefix + "minDelay").c_str(), count > 0 ? userDelayStats[i].getMin() : 0.0);
        recordScalar((prefix + "maxDelay").c_str(), count > 0 ? userDelayStats[i].getMax() : 0.0);
        recordScalar((prefix + "throughputPktsPerSec").c_str(), simDuration > 0.0 ? static_cast<double>(count) / simDuration : 0.0);
    }
}
