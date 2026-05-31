#include <iostream>
#include <vector>
#include <string>
#include <cstdlib>
#include <cstdint>

using namespace std;



string toBinary(int value, int bits)
{
    string s = "";

    for(int i = bits-1; i >= 0; i--)
        s += ((value >> i) & 1) ? '1' : '0';

    return s;
}

//encoding

int running_disparity = -1;

int disparity(uint16_t value)
{
    int ones = 0;

    for(int i = 0; i < 10; i++)
        if(value & (1 << i))
            ones++;

    return (2*ones - 10);
}

uint8_t encode5b6b(uint8_t five_bits, int rd)
{
    switch(five_bits)
    {
        case 0x00: return (rd < 0) ? 0b100111 : 0b011000;
        case 0x01: return (rd < 0) ? 0b011101 : 0b100010;
        case 0x02: return (rd < 0) ? 0b101101 : 0b010010;
        case 0x03: return 0b110001;
        case 0x04: return (rd < 0) ? 0b110101 : 0b001010;
        case 0x05: return 0b101001;
        case 0x06: return 0b011001;
        case 0x07: return (rd < 0) ? 0b111000 : 0b000111;
        case 0x08: return (rd < 0) ? 0b111001 : 0b000110;
        case 0x09: return 0b100101;
        case 0x10: return 0b010101;
        case 0x11: return 0b110100;
        case 0x12: return 0b001101;
        case 0x13: return 0b101100;
        case 0x14: return 0b011100;
        case 0x15: return (rd < 0) ? 0b010111 : 0b101000;
        case 0x16: return (rd < 0) ? 0b011011 : 0b100100;
        case 0x17: return 0b100011;
        case 0x18: return 0b010011;
        case 0x19: return 0b110010;
        case 0x20: return 0b001011;
        case 0x21: return 0b101010;
        case 0x22: return 0b011010;
        case 0x23: return (rd < 0) ? 0b111010 : 0b000101;
        case 0x24: return (rd < 0) ? 0b110011 : 0b001100;
        case 0x25: return 0b100110;
        case 0x26: return 0b010110;
        case 0x27: return (rd < 0) ? 0b110110 : 0b001001;
        case 0x28: return 0b001110;
        case 0x29: return (rd < 0) ? 0b101110 : 0b010001;
        case 0x30: return (rd < 0) ? 0b011110 : 0b100001;
        case 0x31: return (rd < 0) ? 0b101011 : 0b010100;
        
        default: return (five_bits & 0x1F);
    }
}

uint8_t encode3b4b(uint8_t three_bits, int rd)
{
    switch(three_bits)
    {
        case 0x0: return (rd > 0) ? 0b1011 : 0b0100;
        case 0x1: return 0b1001;
        case 0x2: return 0b0101;
        case 0x3: return (rd > 0) ? 0b1100 : 0b0011;
        case 0x4: return (rd < 0) ? 0b0010 : 0b1101;
        case 0x5: return 0b1010;
        case 0x6: return 0b0110;
        case 0x7: return (rd < 0) ? 0b1000: 0b0111;
        default: return (three_bits & 0x07);
    }
}

string encode8b10b(string octet)
{
    uint8_t data = stoi(octet, nullptr, 2);

    uint8_t five_bits  = data & 0x1F;
    uint8_t three_bits = (data >> 5) & 0x07;

    uint16_t encoded = (five_bits << 4) | three_bits;

    return toBinary(encoded,10);
}

//ADC generator

vector<string> ADC_Converter(int numSamples, int adcBits)
{
    vector<string> adcSamples;
    int maxValue = 1 << adcBits;

    cout << "\nGenerated ADC Samples\n";

    for(int i = 0; i < numSamples; i++)
    {
        int sample = rand() % maxValue;
        string bin = toBinary(sample, adcBits);

        cout << "Sample " << i << " : " << bin << endl;
        adcSamples.push_back(bin);
    }

    return adcSamples;
}

//transport layer
vector<vector<string>> transportLayer(vector<string> &adcSamples, int lanes)
{
    vector<string> octets;
    string buffer = "";

    for(string sample : adcSamples)
    {
        buffer += sample;

        while(buffer.size() >= 8)
        {
            octets.push_back(buffer.substr(0,8));
            buffer.erase(0,8);
        }
    }

    if(buffer.size() > 0)
    {
        buffer.append(8 - buffer.size(),'0');
        octets.push_back(buffer);
    }

    vector<vector<string>> laneData(lanes);

    for(int i = 0; i < octets.size(); i++)
        laneData[i % lanes].push_back(octets[i]);

    return laneData;
}

//encoing link layer

vector<vector<string>> linkLayer(vector<vector<string>> &laneData, int F)
{
    vector<vector<string>> encodedLanes;

    for(int l = 0; l < laneData.size(); l++)
    {
        vector<string> laneSymbols;
        int counter = 0;

        for(string octet : laneData[l])
        {
            laneSymbols.push_back(encode8b10b(octet));

            counter++;

            if(counter == F)
            {
                laneSymbols.push_back("KCHAR");
                counter = 0;
            }
        }

        encodedLanes.push_back(laneSymbols);
    }

    return encodedLanes;
}

//Decoding

uint8_t decode6b5b(uint8_t six_bits)
{
    switch(six_bits & 0x3F)
    {
        case 0b100111:
        case 0b011000: return 0x00;

        case 0b011101:
        case 0b100010: return 0x01;

        case 0b101101:
        case 0b010010: return 0x02;

        case 0b110001: return 0x03;

        case 0b110101:
        case 0b001010: return 0x04;

        case 0b101001: return 0x05;

        case 0b011001: return 0x06;

        case 0b111000:
        case 0b000111: return 0x07;

        case 0b111001:
        case 0b000110: return 0x08;

        case 0b100101: return 0x09;

        case 0b010101: return 0x10;

        case 0b110100: return 0x11;

        case 0b001101: return 0x12;

        case 0b101100: return 0x13;

        case 0b011100: return 0x14;

        case 0b010111:
        case 0b101000: return 0x15;

        case 0b011011:
        case 0b100100: return 0x16;

        case 0b100011: return 0x17;

        case 0b010011: return 0x18;

        case 0b110010: return 0x19;

        case 0b001011: return 0x20;

        case 0b101010: return 0x21;

        case 0b011010: return 0x22;

        case 0b111010:
        case 0b000101: return 0x23;

        case 0b110011:
        case 0b001100: return 0x24;

        case 0b100110: return 0x25;

        case 0b010110: return 0x26;

        case 0b110110:
        case 0b001001: return 0x27;

        case 0b001110: return 0x28;

        case 0b101110:
        case 0b010001: return 0x29;

        case 0b011110:
        case 0b100001: return 0x30;

        case 0b101011:
        case 0b010100: return 0x31;

        default: return 0xFF; // invalid 
    }
}

uint8_t decode4b3b(uint8_t four_bits)
{
    switch(four_bits & 0x0F)
    {
        case 0b1011:
        case 0b0100: return 0x0;

        case 0b1001: return 0x1;

        case 0b0101: return 0x2;

        case 0b1100:
        case 0b0011: return 0x3;

        case 0b0010:
        case 0b1101: return 0x4;

        case 0b1010: return 0x5;

        case 0b0110: return 0x6;

        case 0b1000:
        case 0b0111: return 0x7;

        default: return 0xFF; // invalid
    }
}

string decode8b10b(string symbol)
{
    uint16_t encoded = stoi(symbol, nullptr, 2);

    uint8_t five_bits  = (encoded >> 4) & 0x1F;
    uint8_t three_bits = encoded & 0x07;

    uint8_t data = (three_bits << 5) | five_bits;

    return toBinary(data,8);
}

//decoding link layer

vector<vector<string>> decodeLinkLayer(vector<vector<string>> &encodedLanes)
{
    vector<vector<string>> decoded;

    for(auto &lane : encodedLanes)
    {
        vector<string> temp;

        for(string s : lane)
        {
            if(s == "KCHAR") continue;
            temp.push_back(decode8b10b(s));
        }

        decoded.push_back(temp);
    }

    return decoded;
}

//mergin lanes

vector<string> mergeLanes(vector<vector<string>> &lanes)
{
    vector<string> octets;

    int maxSize = 0;

    for(auto &lane : lanes)
        maxSize = max(maxSize, (int)lane.size());

    for(int i = 0; i < maxSize; i++)
        for(int l = 0; l < lanes.size(); l++)
            if(i < lanes[l].size())
                octets.push_back(lanes[l][i]);

    return octets;
}

//reconstruction of bitstreams

string reconstructBitstream(vector<string> &octets)
{
    string bits = "";

    for(string o : octets)
        bits += o;

    return bits;
}

//recover ADC samples

vector<string> recoverADCSamples(string bitstream,int adcBits,int numSamples)
{
    vector<string> samples;

    int pos = 0;

    for(int i = 0; i < numSamples; i++)
    {
        samples.push_back(bitstream.substr(pos, adcBits));
        pos += adcBits;
    }

    return samples;
}

//////////////////////////////////////////////////////////
// MAIN
//////////////////////////////////////////////////////////

// int main()
// {
//     int numSamples, adcBits, lanes, F;

//     cout << "Enter number of samples: ";
//     cin >> numSamples;

//     cout << "Enter ADC resolution (bits): ";
//     cin >> adcBits;

//     cout << "Enter number of lanes: ";
//     cin >> lanes;

//     cout << "Enter octets per frame (F): ";
//     cin >> F;

//     vector<string> adcSamples = ADC_Converter(numSamples, adcBits);

//     vector<vector<string>> laneData = transportLayer(adcSamples, lanes);

//     vector<vector<string>> finalData = linkLayer(laneData, F);

//     cout << "\n--- Encoded Output ---\n";

//     for(int l = 0; l < finalData.size(); l++)
//     {
//         cout << "Lane " << l << " : ";

//         for(string s : finalData[l])
//             cout << s << " ";

//         cout << endl;
//     }

    //////////////////////////////////////////////////////
    // DECODING PIPELINE
    //////////////////////////////////////////////////////


int main()
{
    int numSamples, adcBits, lanes, F;

    cout << "Enter number of samples: ";
    cin >> numSamples;

    cout << "Enter ADC resolution (bits): ";
    cin >> adcBits;

    cout << "Enter number of lanes: ";
    cin >> lanes;

    cout << "Enter octets per frame (F): ";
    cin >> F;

    //////////////////////////////////////////////////////
    // ADC Sample Generation
    //////////////////////////////////////////////////////

    vector<string> adcSamples = ADC_Converter(numSamples, adcBits);

    //////////////////////////////////////////////////////
    // Transport Layer
    //////////////////////////////////////////////////////

    vector<vector<string>> laneData = transportLayer(adcSamples, lanes);

    cout << "\n--- Transport Layer Output (Before Encoding) ---\n";

    for(int l = 0; l < laneData.size(); l++)
    {
        cout << "Lane " << l << " : ";

        for(string s : laneData[l])
            cout << s << " ";

        cout << endl;
    }

    //////////////////////////////////////////////////////
    // Link Layer Encoding
    //////////////////////////////////////////////////////

    vector<vector<string>> finalData = linkLayer(laneData, F);

    cout << "\n--- Link Layer Encoding (8b → 10b) ---\n";

    for(int l = 0; l < finalData.size(); l++)
    {
        cout << "Lane " << l << " : ";

        for(string s : finalData[l])
            cout << s << " ";

        cout << endl;
    }

    //////////////////////////////////////////////////////
    // Link Layer Decoding
    //////////////////////////////////////////////////////

    vector<vector<string>> decodedLanes = decodeLinkLayer(finalData);

    cout << "\n--- Link Layer Decoding (10b → 8b) ---\n";

    for(int l = 0; l < decodedLanes.size(); l++)
    {
        cout << "Lane " << l << " : ";

        for(string s : decodedLanes[l])
            cout << s << " ";

        cout << endl;
    }

    //////////////////////////////////////////////////////
    // Merge Lanes
    //////////////////////////////////////////////////////

    vector<string> recoveredOctets = mergeLanes(decodedLanes);

    //////////////////////////////////////////////////////
    // Reconstruct Bitstream
    //////////////////////////////////////////////////////

    string reconstructedBits = reconstructBitstream(recoveredOctets);

    //////////////////////////////////////////////////////
    // Recover ADC Samples
    //////////////////////////////////////////////////////

    vector<string> recoveredSamples =
        recoverADCSamples(reconstructedBits, adcBits, numSamples);

    cout << "\n--- Recovered ADC Samples ---\n";

    for(int i = 0; i < recoveredSamples.size(); i++)
        cout << "Sample " << i << " : " << recoveredSamples[i] << endl;

    return 0;
}
