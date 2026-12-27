#include <iostream>
#include <limits>
#include <stdexcept>
#include <sstream>
#include <string>
#include "sff/hypoinverse2000/eventSummaryLine.hpp"
#include "sff/hypoinverse2000/stationArchiveLine.hpp"
#include "sff/hypoinverse2000/eventSummary.hpp"
#include "sff/utilities/time.hpp"
#include <gtest/gtest.h>

namespace 
{
using namespace SFF::HypoInverse2000;

TEST(Hypo2000, EventSummaryLine)
{
    const std::string line = "202003181320217640 4594112  399  771    24 83  4  1633184  88154 5  44298     33    1  44  87  4     100    47       D 24 L237 20         60363637L237  20        5FUUP1";
    EventSummaryLine summary;
    SFF::Utilities::Time originTime;
    EXPECT_NO_THROW(summary.unpackString(line));
    EXPECT_NO_THROW(originTime = summary.getOriginTime());
    std::stringstream sstream;
    sstream << originTime;
    EXPECT_EQ(sstream.str(),
              std::string("2020-03-18T13:20:21.760000"));
    EXPECT_EQ(originTime.getYear(), 2020);
    EXPECT_EQ(originTime.getMonth(), 3);
    EXPECT_EQ(originTime.getDayOfMonth(), 18);
    EXPECT_EQ(originTime.getHour(), 13);
    EXPECT_EQ(originTime.getMinute(), 20);
    EXPECT_EQ(originTime.getSecond(), 21);
    EXPECT_EQ(originTime.getMicroSecond(), 760000);
    EXPECT_NEAR(summary.getLatitude(), 40.7657, 1.e-4);
    auto lon = summary.getLongitude();
    if (lon > 180){lon = lon - 360;}
    EXPECT_NEAR(lon, -112.066, 1.e-3);
    EXPECT_NEAR(summary.getDepth(), 7.71, 1.e-2);
    EXPECT_EQ(summary.getNumberOfWeightedResiduals(), 24);
    EXPECT_NEAR(summary.getDistanceToClosestStation(), 4, 1.e-1);
    EXPECT_NEAR(summary.getAzimuthalGap(), 83, 1.e-1);
    EXPECT_NEAR(summary.getResidualTravelTimeRMS(), 0.16, 1.e-2);
    EXPECT_NEAR(summary.getPreferredMagnitude(), 2.37, 1.e-2);

    EXPECT_EQ(summary.getPreferredMagnitudeLabel(), 'L');
    EXPECT_EQ(summary.getNumberOfSWeightedResiduals(), 1);
    EXPECT_EQ(summary.getNumberOfFirstMotions(), 4);
    EXPECT_EQ(summary.getEventIdentifier(),
              static_cast<uint64_t> (60363637));
    EXPECT_NEAR(summary.getHorizontalError(), 0.44, 1.e-10);
    EXPECT_NEAR(summary.getVerticalError(), 0.87, 1.e-10);
    auto lineOut = summary.packString();
    EXPECT_EQ(lineOut.substr(85, 8), line.substr(85, 8));
    std::cout << line << std::endl;
    std::cout << lineOut << std::endl; 
}

TEST(Hypo2000, LocationErrors)
{
    EventSummaryLine line;
    EXPECT_FALSE(line.haveHorizontalError());
    EXPECT_FALSE(line.haveVerticalError());
    EXPECT_THROW(static_cast<void> (line.getHorizontalError()), std::runtime_error);
    EXPECT_THROW(static_cast<void> (line.getVerticalError()), std::runtime_error);

    // Y2000 columns 86-89 and 90-93, in hundredths of a kilometer.
    const std::string prefix(85, ' ');
    line.unpackString(prefix + "   09999");
    EXPECT_DOUBLE_EQ(line.getHorizontalError(), 0.0);
    EXPECT_DOUBLE_EQ(line.getVerticalError(), 99.99);
    EXPECT_EQ(line.packString().substr(85, 8), "   09999");

    line.unpackString(prefix + "      42");
    EXPECT_FALSE(line.haveHorizontalError());
    EXPECT_DOUBLE_EQ(line.getVerticalError(), 0.42);
    line.unpackString(prefix + " 123  4");
    EXPECT_DOUBLE_EQ(line.getHorizontalError(), 1.23);
    EXPECT_FALSE(line.haveVerticalError());
    line.unpackString(prefix + "****12x3");
    EXPECT_FALSE(line.haveHorizontalError());
    EXPECT_FALSE(line.haveVerticalError());

    line.setHorizontalError(1.236);
    line.setVerticalError(4.561);
    EXPECT_EQ(line.packString().substr(85, 8), " 124 456");
    EXPECT_THROW(line.setHorizontalError(-0.01), std::invalid_argument);
    EXPECT_THROW(line.setVerticalError(100), std::invalid_argument);
    EXPECT_THROW(line.setHorizontalError(std::numeric_limits<double>::quiet_NaN()),
                 std::invalid_argument);
    EXPECT_THROW(line.setVerticalError(std::numeric_limits<double>::infinity()),
                 std::invalid_argument);
    line.clear();
    EXPECT_FALSE(line.haveHorizontalError());
    EXPECT_FALSE(line.haveVerticalError());
    EXPECT_EQ(line.packString().substr(85, 8), "        ");
}

TEST(Hypo2000, StationArchiveLine)
{
    std::string pPickString("RBU  UU  EHZ IPU0202003181320 2596 -14198        0                   0     218110 0      84 85227    300     D 02");
    //std::string sPickString("NOQ  UU  HHN    4202003181320             2689ES 2 -15   1424 0 24       0 1341210  14     199   251       0J L01");
    std::string sPickString("NOQ  UU  HHN    4202003181320             2689ES 2  -8   1424 0 24       0 1341210  14     199   251       0J L01");

    std::string pPickStringMS("RBU  UU  EHZ IPU0202003181320 2506 -14198        0                   0     218110 0      84 85227    300     D 02");
    std::string sPickStringMS("NOQ  UU  HHN    4202003181320             2609ES 2  -8   1424 0 24       0 1341210  14     199   251       0J L01");
    
    SFF::Utilities::Time pickTime;
    StationArchiveLine pPick;  
try
{
 pPick.unpackString(pPickString);
}
catch (const std::exception &e)
{
 std::cout << e.what() << std::endl;
}
    EXPECT_NO_THROW(pPick.unpackString(pPickString));
    EXPECT_EQ(pPick.getNetworkName(), "UU");
    EXPECT_EQ(pPick.getStationName(), "RBU");
    EXPECT_EQ(pPick.getChannelName(), "EHZ");
    EXPECT_EQ(pPick.getLocationCode(), "02");
    EXPECT_EQ(pPick.getPRemark(), "IP");
    EXPECT_EQ(pPick.getFirstMotion(), 'U');
    EXPECT_EQ(pPick.getPWeightCode(), 0);
    EXPECT_NO_THROW(pickTime = pPick.getPPickTime());
    std::stringstream pstream;
    pstream << pickTime;
    EXPECT_EQ(pstream.str(), std::string("2020-03-18T13:20:25.960000"));
    EXPECT_NEAR(pPick.getPResidual(), -0.14, 1.e-2);
    EXPECT_NEAR(pPick.getPWeightUsed(), 1.98, 1.e-2);
    EXPECT_EQ(pPick.getPDelayTime(), 0);
    EXPECT_NEAR(pPick.getEpicentralDistance(), 21.8, 1.e-1);
    EXPECT_NEAR(pPick.getTakeOffAngle(), 110, 1.e-1);
    EXPECT_NEAR(pPick.getPImportance(), 0.3, 1.e-1);
    EXPECT_NEAR(pPick.getDurationMagnitude(), 2.27, 1.e-2);
    EXPECT_FALSE(pPick.haveAmplitudeMagnitude());
    EXPECT_EQ(pPick.getDurationMagnitudeLabel(), 'D');
    EXPECT_FALSE(pPick.haveDataSourceCode());
    EXPECT_EQ(pPick.getDurationMagnitudeWeightCode(), 0);
    EXPECT_FALSE(pPick.haveAmplitudeMagnitudeWeightCode());
    EXPECT_FALSE(pPick.haveAmplitude());
    EXPECT_FALSE(pPick.haveAmplitudeUnits());
    EXPECT_NEAR(pPick.getAzimuth(), 85, 1.e-1); 
    EXPECT_FALSE(pPick.havePeriodOfAmplitudeMeasurement());
    EXPECT_NEAR(pPick.getCodaDuration(), 84, 1.e-1);
    auto pstring = pPick.packString();
    EXPECT_EQ(pstring, pPickString);
    std::cout << pPickString << std::endl;
    std::cout << pstring << std::endl;

    StationArchiveLine sPick;
    EXPECT_NO_THROW(sPick.unpackString(sPickString));
    EXPECT_EQ(sPick.getNetworkName(), "UU");
    EXPECT_EQ(sPick.getStationName(), "NOQ");
    EXPECT_EQ(sPick.getChannelName(), "HHN");
    EXPECT_EQ(sPick.getLocationCode(), "01");
    EXPECT_EQ(sPick.getSRemark(), "ES");
    EXPECT_FALSE(sPick.haveFirstMotion());
    EXPECT_EQ(sPick.getSWeightCode(), 2);
    pickTime = sPick.getSPickTime();
    std::stringstream sstream;
    sstream << pickTime;
    EXPECT_EQ(sstream.str(), std::string("2020-03-18T13:20:26.890000"));
    EXPECT_NEAR(sPick.getSResidual(), -0.08, 1.e-2); //-0.15, 1.e-2);
    EXPECT_NEAR(sPick.getSWeightUsed(), 0.24, 1.e-2);
    EXPECT_EQ(sPick.getSDelayTime(), 0);
    EXPECT_NEAR(sPick.getEpicentralDistance(), 13.4, 1.e-1);
    EXPECT_NEAR(sPick.getTakeOffAngle(), 121, 1.e-1);
    EXPECT_EQ(sPick.getSImportance(), 0);
    EXPECT_NEAR(sPick.getAmplitudeMagnitude(), 2.51, 1.e-2);
    EXPECT_FALSE(sPick.haveDurationMagnitude());
    EXPECT_EQ(sPick.getAmplitudeMagnitudeLabel(), 'L');
    EXPECT_EQ(sPick.getDataSourceCode(), 'J');
    EXPECT_EQ(sPick.getAmplitudeMagnitudeWeightCode(), 0);
    EXPECT_FALSE(sPick.haveDurationMagnitudeWeightCode());
    EXPECT_NEAR(sPick.getAmplitude(), 14.24, 1.e-2);
    EXPECT_EQ(sPick.getAmplitudeUnits(), AmplitudeUnits::PEAK_TO_PEAK);
    EXPECT_NEAR(sPick.getAzimuth(), 199, 1.e-1);
    EXPECT_NEAR(sPick.getPeriodOfAmplitudeMeasurement(), 0.14, 1.e-2);
    EXPECT_FALSE(sPick.haveCodaDuration());
    auto sstring = sPick.packString();
    EXPECT_EQ(sstring, sPickString);
    std::cout << sPickString << std::endl;
    std::cout << sstring << std::endl;

    pPick.unpackString(pPickStringMS);
    auto pPickTime = pPick.getPPickTime();
    std::stringstream pstreamMS;
    pstreamMS << pPickTime;
    EXPECT_EQ(pstreamMS.str(), std::string("2020-03-18T13:20:25.060000"));

    sPick.unpackString(sPickStringMS);
    auto sPickTime = sPick.getSPickTime();
    std::stringstream sstreamMS;
    sstreamMS << sPickTime;
    EXPECT_EQ(sstreamMS.str(), std::string("2020-03-18T13:20:26.090000"));

    pPick.setPPickTime(pPickTime);
    sPick.setSPickTime(sPickTime);
    pstring = pPick.packString();
    sstring = sPick.packString();
    EXPECT_EQ(pstring, pPickStringMS);
    EXPECT_EQ(sstring, sPickStringMS);
}

}
