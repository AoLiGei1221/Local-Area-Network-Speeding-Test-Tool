Local Area Network Speed Testing Tool
======================================================
****
| Author  |
| ---------- |
| Emma Gong (1007819951) |
| Haoqian Zhang (1007737175) |
| JiaQi(Rebecca) Huang (1008155746) |
****
A Local Area Network (LAN) Speed Testing Tool is designed to measure and analyze the round trip time and bandwidth within a LAN environment. It evaluates the performance in the network within a certain number of host. Such network will include host, switch, controller, etc.  This tool is essential for network administrators and IT professionals to identify bottlenecks, optimize network configurations, and ensure efficient data transmission across the network. By providing detailed insights into network performance, a LAN Speed Testing Tool helps in maintaining optimal network health and supports troubleshooting efforts. 

## Table of Contents

- [Project Accomplishment](#project-accomplishment)
- [Team Members With Contributions](#team-members)
- [Usage](#usage)
- [Implementation Details and Documentation](#implementation-details)
- [Analysis and Discussion, Results](#analysis-and-discussion)
- [Concluding Remarks](#concluding-remarks)
- [Lessons Learned](#lessons-learned)
- [Video Demonstration](#video-demonstration)

## Project Accomplishment
We have successfully developed a comprehensive LAN performance analysis tool featuring four operational modes: TCP, PING, FTP, and UDP. These modes enable detailed testing of network bandwidth and round-trip latency across various protocols. The tool provides users with intuitive metrics, such as bandwidth and round-trip time (RTT), offering valuable insights into network performance. By integrating multiple protocols into a unified platform, our solution ensures accurate diagnostics and adaptability for diverse network conditions. This accomplishment empowers users to evaluate and optimize their local network infrastructure effectively.

## Team Members
- <span style="font-size:18px;"><strong>Emma Gong</strong></span>  
  Contributions:  
  Emma primarily worked on the development of the UDP test mode, taking charge of designing and implementing both the client and server components. Her responsibilities included coding the packet transmission and reception mechanisms, accurately tracking the bytes and packets sent and received, and developing statistical analysis for key metrics such as bandwidth, jitter, and packet loss. Additionally, Emma collaborated with Jia Qi to enhance the TCP mode by implementing a fixed-size sliding window mechanism. She took charge of leveraging multithreading, developing a streamlined queuing system, and implementing retransmission logic.

- <span style="font-size:18px;"><strong>Jia Qi (Rebecca) Huang</strong></span>  
  Contributions:  
  JiaQi played a central role in developing the TCP test mode. She developed the stop-and-wait protocol for reliable data transfer, as well as server-side functionality to correctly track received sequence numbers, buffer out-of-order packets, and handle duplicate or cumulative acknowledgments. Furthermore, Jia Qi collaborated with Emma to develop the sliding window mechanism. She designed and implemented the logic for packet sending, receiving, and timeout management. In addition to her implementation efforts, Jia Qi dedicated significant time to debugging and optimizing the TCP test mode.

- <span style="font-size:18px;"><strong>Haoqian (Frank) Zhang</strong></span>  
  Contributions: 
  Frank played a key role in developing the Ping test mode and FTP functionalities. For the Ping test mode, he manually constructed ICMP and ARP packet headers, ensuring precise transmission and reception of diagnostic packets. He implemented a multi-threaded packet processing system and performed statistical analyses to calculate key metrics such as RTT and packet loss, providing valuable insights into network performance. In the FTP mode, Frank designed and implemented the client and server components, focusing on file transfer mechanisms such as uploads and downloads, and ensured efficient communication between the client and server.

## Usage
**How to run our code**
### 1. Set Up the Environment
1. Mininet VM from CSCD58 is required.
2. We need the mininet environment to enable x-forwarding
3. Install Gnuplot in the Mininet environment: 
  ```bash
  sudo apt update
  sudo apt install gnuplot -y
  ```
4. Install the ncurses library in the Mininet environment: 
  ```bash
  sudo apt-get update
  sudo apt-get install libncurses-dev
  ```

5. Create and configure your own topology using Miniedit.

6. Open the terminal of a host in your configured topology, navigate to our project folder and execute: `make`. This will automatically compile lan_test.c. Follow the subsequent instructions to run the program with the required command-line arguments.

### 2. Running the Ping Mode
To use the Ping mode of the LAN test tool, execute the following command:
```bash
./lan_test --test=ping --packets_num=<NUM_PACKETS> --packets_size=<PACKET_SIZE> --packets_interval=<INTERVAL> --ip=<TARGET_IP>
```
For a shorter version, you can use:
```bash
./lan_test --test=ping -num=<NUM_PACKETS> -size=<PACKET_SIZE> -i=<INTERVAL> --ip=<TARGET_IP>
```
Example:<br>
Send 10 packets of size 256 bytes, with an interval of 1 second to the target IP 10.1.1.2
```bash
./lan_test --test=ping -num=10 -size=256 -i=1 --ip=10.1.1.2
```

### 3. Running the TCP Mode
To run the TCP mode of the LAN test tool, ensure the following:<br><br>
**Start the Server:**
1. Open the terminal on the destination host.
2. Navigate to the `TCP/server` folder in the project directory.
3. Run the following commands:
  ```bash
  make
  ./server <DST_PORT>
  ```
**Execute the Test:**<br>
On the client host, run the following command:
  ```bash
  ./lan_test --test=tcp --dst_ip=<DST_IP>  --dst_port=<DST_PORT>  --src_port=<SRC_PORT>  --packets_size=<PACKET_SIZE> --duration=<DURATION> --mode=<SAW | SWF>
  ```
  - The `src_port`, `packets_size`, `duration`, and `mode` parameters are optional.
  - Default values:
    - src_port: 5431
    - packets_size: 1460 bytes
    - duration: 5 seconds
    - mode: SAW (Stop And Wait)

Example:
```bash
./lan_test --test=tcp --dst_ip=10.0.0.2  --dst_port=101  --src_port=1234  --packets_size=1024 --duration=7 --mode=SAW
```
### 4. Running the UDP Mode
To run the UDP mode of the LAN test tool, ensure the following:<br><br>
**Start the Server:**
1. Open the terminal on the destination host.
2. Navigate to the `UDP/server` folder in the project directory.
3. Run the following commands:
  ```bash
  make
  cd output
  ./server
  ```
**Execute the Test:**<br>
On the client host, run the following command:
```bash
./lan_test --test=udp --src_port=<SRC_PORT> --dst_ip=<DST_IP> --dst_port=<DST_PORT> --packets-size=<PACKET_SIZE> --rate=<RATE> --duration=<DURATION>
```
For a shorter version, you can use:
```bash
./lan_test --test=udp -scr_p=<SRC_PORT> -dst_i=<DST_IP> -dst_p=<DST_PORT> -size=<PACKET_SIZE> --rate=<RATE> -dur=<DURATION>
```
- The `packets-size`, `rate`, `duration`, and `src_port` parameters are optional.
  - Default values:
    - src_port: 5431
    - packets_size: 1470 bytes
    - duration: 10 seconds
    - rate: 10000000 bps

Example:
```bash
./lan_test --test=udp -scr_p=1000 -dst_i=10.1.1.2 -dst_p=1001 -size=1470 --rate=10000000 -dur=10
```
### 5. Running the FTP Mode
```bash
./lan_test --test=ftp --dst_ip=<DST_IP> --dst_port=<DST_PORT>
```
OR here is a short version
```bash
./lan_test --test=ftp -dst_i=<DST_IP> -dst_p=<DST_PORT>
```
And then run the server in another host's terminal
**Start the Server:**
1. Open the terminal on the destination host.
2. Navigate to the `FTP/server` folder in the project directory.
3. Run the following commands:
  ```bash
  make
  ./server <PORT_NUMBER>
  ```
Example: 
  ```bash
  ./server 1000
  ```
## Implementation Details

In this project, we implemented four distinct testing modes: Ping Test (using ICMP), UDP, TCP, and FTP. Each mode is designed to evaluate specific aspects of network performance, leveraging different protocols to analyze bandwidth, round-trip time (RTT), and other critical metrics.

### 1. Ping Test (ICMP)
**Description:**  
The Ping Test utilizes ICMP at the data link layer to measure round-trip time (RTT) and verify network connectivity. We implemented this mode by constructing custom ICMP, IP, and Ethernet frames for precise control over packet structure and transmission.

- **Packet Assembly:**  
  - Custom ICMP packets are created using the `create_icmp_echo_header` function, which initializes the ICMP Echo Request type, sequence number, identifier, and calculates the checksum to ensure integrity. 
  - The IP headers are generated via the `create_ip_header` function, which sets fields such as source and destination addresses, TTL, and protocol type (ICMP).
  - Ethernet headers are assembled using the `create_eth_header` function to include source and destination MAC addresses and define the protocol type as IPv4.

- **Threading Mechanism:**  
  - A dedicated thread handles the reception of ICMP packets using the `receive_icmp_packets` function.
  - Another thread processes ARP replies, resolving MAC addresses through the `receive_arp_packets` function
  - Packet transmission, including sending ARP and ICMP packets, is managed in the main thread.


- **Performance Metrics:**  
  - RTT values are measured and aggregated to compute minimum, maximum, and average times.
  - Packet loss is tracked, providing users with reliability insights.

- **Error Handling:**  
  - If ARP resolution or ICMP replies fail, retries and error notifications are initiated to ensure robust operation.

This low-level implementation ensures accurate measurement and control over the Ping Test, offering detailed insights into network connectivity and latency.

### 2. UDP Test
**Description:**  
The UDP implementation consists of a client and server that interact over both TCP (for control) and UDP (for data transmission). The system is designed to measure metrics such as bandwidth, jitter, packet loss, and out-of-order packets.

**Client Implementation:**  

- **TCP Control Connection:**  
  - Establishes a control connection to the server over TCP.
  - Sends test parameters (e.g., packet size, duration, destination port) using the cJSON library to encode data into JSON format. This ensures a lightweight and structured data exchange, and enhances maintainability by adhering to a standard format.
  - Receives computed statistics from the server via TCP for summary generation.
- **UDP Packet Transmission:**
  - Creates a UDP socket and prepares data packets with sequence numbers and timestamps (sending time, used by the server to calculate jitter).
  - Sends packets at a user-specified rate, with a rate-limiting mechanism that ensures the transmission rate is capped at the specified rate but may slightly exceed it, staying within a 1% margin.
  - Tracks the total bytes and packets sent during the test for summary generation.
- **Statistical Analysis:**
  - Computes metrics such as bandwidth and packet loss.
  - Displays a detailed summary in the terminal using ncurses for an enhanced user interface.

**Server Implementation:**

- **Handling Client Connections:**  
  - Accepts incoming TCP connections and decodes the JSON-encoded test parameters sent by the client using cJSON.
  - Spawns a new thread for each client to independently handle TCP control and UDP data reception.
- **Handling Client Connections:**  
  - Creates a UDP socket and binds it to the destination port specified in the test parameters received from the client. This socket is then used to receive packets from the client.
  - Tracks sequence numbers to detect out-of-order packets and lost packets.
  - Computes jitter based on the time difference between packet arrivals, following the exponential moving average approach from RFC 1889.
  - Consolidates metrics such as total packets received and bytes received.
- **Returning Statistics:**  
  - Encodes the computed statistics into a JSON object using cJSON and sends it back to the client over the established TCP connection.

**Code Structure:**

- **`main.c`:**  
  - Manages command-line arguments for test configuration.
  - Establishes a TCP connection to transmit user-specified test parameters encoded in JSON format and later receives the test statistics from the server for analysis and display."
- **`udp_helpers.c`:**  
  - Contains functions for initializing sockets, sending UDP packets, and rate control.
- **`server.c`:**  
  - Handles both TCP and UDP operations, running tests in a multithreaded environment.

### 3. TCP Test
**Description:**  
The TCP implementation includes both client and server components, enabling testing of reliable data transfer using two modes: Stop-and-Wait (SAW) and Sliding Window Fixed Size (SWF). These modes provides measurement of RTT, bandwidth, and optimal transmission parameters.

**Client Implementation:**  

- **TCP Connection Setup:** 
  - Establishes a TCP connection with the server using the specified destination IP and port​.
  - Uses the connection to transmit packets and receive acknowledgments.
  - Leverages the TAILQ system queue library for efficient management of received packets, packets waiting for ACK, and packets ready be send.
- **Stop-and-Wait Mode (SAW):**  
  - Sends one packet and waits for an acknowledgment (ACK) before transmitting the next packet.
  - Retransmits packets if no ACK is received within a timeout period (up to five retries).
  - Records the RTT of each packet and stores it in an RTT queue for calculating metrics such as average, maximum, and minimum RTT.
  - Writes each rtt entry to a file for graphing and further analysis.
- **Sliding Window Mode (SWF):**
  - Sending multiple packets concurrently up to a fixed window size:
    - Processes ACKs to track which packets have been acknowledged and manages the next set of packets for transmission..
    - Handles retransmissions for lost packets using timeout and fast retransmit (triggered by three duplicate ACKs).
  - Window Optimization:
    - Iteratively tests different window sizes (increasing by 5 packets each step) for 3-second intervals to determine the window size that maximizes bandwidth.
    - Uses the optimal window size for the final test, running it for the user-specified duration.
    - Tracks RTT and bandwidth metrics throughout the test for summary generation.

**Multithreading and Queueing in Sliding Window Mechanism:** <br>
Multithreading and queueing is utilized extensively in the sliding window mechanism to ensure efficient handling of concurrent operations and packet tracking.

- **Queues:**
  - `recv_queue`: For received packets not yet processed.
  - `ack_queue`: For packets sent but awaiting acknowledgment.
  - `send_queue`: For packets ready to be sent.
  - `bw_queue`: For bandwidth calculations during the test.
  - `rtt_queue`: For storing RTTs of transmitted packets.
  - The TAILQ system queue library is used for its efficient insertion and removal operations.
- **Main Thread:** 
  - Handles sending packets from the send_queue based on the current window size. For each test, we will initialize sufficient amount of entries in the sending queue.
  - Pauses transmission if the window is full, resuming when signaled by another thread (ACK received or timeout detected).
  - Extracts the largest ACK from the `recv_queue` and cleans up entries in the `ack_queue` with sequence numbers less than the largest ACK.
  - Retransmit packet using function `fast_retransmit` or `timeout_retransmit` as necessary.
- **Packet Receiver Thread:** 
  - Continuously monitors for incoming ACKs.
  - Adds received ACKs to the `recv_queue`  with thread-safe access via a mutex(`queue_lock`).
  - Signals the main thread via a condition variable (`queue_cond`) to manage the transmission window and send more packets.
- **Timeout Thread:** 
  - Periodically checks for timeouts in the `ack_queue` and signals the main thread to retransmit as needed.
  - Calculates bandwidth once per second based on total bytes sent, updating the `bw_queue` to assist in finding the optimal window size.

**Server Implementation:**

- **Single-Client Handling:**
  - Processes one client connection at a time in a single-threaded manner.
  - Receives packets, sends cumulative ACKs, and buffers out-of-order packets.
- **Packet Processing:**
  - Checks sequence numbers of incoming packets.
  - Buffers out-of-order packets in a queue and processes them sequentially once missing packets arrive.
  - Efficiently manages buffer space to ensure reliable data reception without overflow​. Drops packets when the buffer is full or received duplicate packets.
- **Acknowledgment Mechanism:**
  - Sends cumulative ACKs to confirm receipt of all packets up to the last correctly received sequence number.
  - Sends duplicate ACKs when out-of-order packets are detected to help the client trigger retransmissions efficiently.

**Code Structure:**

- **`main.c`:**  
  - Manages command-line arguments for test configuration.
  - Manages test initialization and execution for Stop-and-Wait (SAW) and Sliding Window Fixed Size (SWF) modes.
  - Calls helper functions for TCP socket setup, connection handling, and results processing.
- **`stop_wait_helper.c`/ `stop_wait_helper.h`:**  
  - Implements the Stop-and-Wait protocol.
  - Sends a single packet, waits for an acknowledgment (ACK), and retransmits on timeout.
  - Records RTT and stores it in an RTT queue for later analysis.
  - Outputs RTT results to a file for visualization.
- **`sliding_helper.c`/ `sliding_helper.h`:**  
  - Implements the Sliding Window protocol.
  - Intialize threads and queues.
  - Sends multiple packets concurrently up to a fixed window size.
  - Handles acknowledgment processing, timeout detection, and retransmissions.
  - Includes bandwidth optimization logic to determine the ideal window size.
  - Tracks RTT and bandwidth metrics, storing results in dedicated queues for analysis.
- **`server.c`:**  
  - Listens for incoming client connections and processes one client at a time.
  - Handles packet reception, acknowledgment, and buffering of out-of-order packets.

### 4. FTP Test
**Description:**  
The FTP mode allows clients to upload and download files to and from a server, measuring file transfer performance and providing bandwidth statistics. The implementation includes client and server-side functionality to handle file operations over a TCP connection.

- **File Upload (Client to Server):**  
  - The client sends a request to upload a file using the `u` command, followed by the file index.
  - The `SendFileOverSocket` function on the client side:
    - Retrieves the file's size and sends it to the server.
    - Splits the file into blocks (1024 bytes each) and transmits them sequentially over the socket.
    - Tracks the elapsed time and calculates bandwidth (in Mbps) for performance analysis.
  - The server:
    - Receives the file size and data in blocks.
    - Writes the received data to a file on disk and logs the total bytes received.

- **File Download (Server to Client):**  
  - The client requests a file download using the `d` command with the file index.
  - The server verifies the file's existence, sends an acknowledgment, and initiates file transmission using the `SendFileOverSocket` function.
  - The client:
    - Receives the file in blocks and writes it to disk while verifying the total bytes received.

- **Directory Listing:**  
  - Clients can list files on the server or their local directory using the `ls server` or `ls client` commands.
  - The server generates a list of files using the `listClientFiles` function and sends it to the client for display.

- **Threaded Connection Handling:**  
  - On the server side, each client connection is handled in a separate thread using the `ConnectionHandler` function. This ensures parallel processing of multiple client requests.

- **Error Handling:**  
  - Both client and server include robust error checks for file operations, socket communication, and memory allocation. For example:
    - Invalid file indices return appropriate error messages.
    - File existence is verified before upload or download operations.

- **Performance Metrics:**  
  - During uploads and downloads, the client records the elapsed time and calculates transfer bandwidth, providing insights into the performance of the FTP mode.

### Additional Features:
- **Command Parsing:**  
  Both client and server support multiple commands (`ls`, `u`, `d`, `bye`) with clear and user-friendly responses.
- **Resource Management:**  
  All open file descriptors and dynamically allocated memory are properly closed or freed after each operation to prevent resource leaks.

This FTP implementation provides a robust and efficient mechanism for file transfers in the LAN environment, with performance insights that aid in evaluating the network's capabilities.

## Analysis and Discussion

![Ping Test Analysis](images/ping_1.png)
<p align="center">  
  *Figure 1: Ping Test Analysis showing RTT values over time.*
</p>
Analysis: The graph shows the Ping Test results, with an initial RTT spike due to ARP resolution, followed by stable low latency. The mean RTT is 0.13 ms, and the median is 0.03 ms, indicating minimal latency variability. The network demonstrates reliability with a standard deviation of 0.27 ms over 10 packets.<br><br>

![TCP (SAW) Test Analysis](images/tcp_saw.png)
<p align="center">  
  *Figure 2: TCP (SAW) Analysis showing RTT values for the First 3000 Packets.*
</p>
Analysis: The graph depicts the RTT values measured during the TCP Stop-and-Wait test. The RTT initially fluctuates with a few notable spikes, likely due to retransmissions before stabilizing over time. Despite these early fluctuations, the majority of RTT values converge to a consistent range, demonstrating the reliability of the Stop-and-Wait protocol under stable conditions.<br><br>

Some References or documentations are be used in our project:
1. http://www.yolinux.com/TUTORIALS/LinuxTutorialPosixThreads.html
2. https://man7.org/linux/man-pages/man7/pthreads.7.html
3. https://stackoverflow.com/questions/4204666/how-to-list-files-in-a-directory-in-a-c-program
4. https://dev.to/deciduously/how-to-make-a-makefile-1dep

## Concluding Remarks
This project successfully implemented a versatile LAN testing tool with four modes: Ping (ICMP), UDP, TCP, and FTP. Each mode provides valuable insights into network performance through detailed metrics:
- **Ping Mode**: Measures RTT and analyzes network reliability.
- **UDP Mode**: Evaluates connectionless performance with metrics such as jitter, packet loss, and bandwidth.
- **TCP Mode**: Implements both Stop-and-Wait (SAW) and Sliding Window Fixed Size (SWF) protocols to measure RTT, throughput, and transmission efficiency under reliable data transfer conditions. The sliding window mechanism integrates multithreading for efficient packet handling and bandwidth optimization.
- **FTP Mode**: Demonstrates reliable file transfer capabilities using the TCP protocol.

By integrating features such as raw sockets, multithreading, and structured queue management (via TAILQ), this tool provides a robust framework for evaluating network efficiency. The inclusion of statistical analysis enhances its ability to pinpoint performance bottlenecks and optimize network diagnostics.

### Future Improvements
1. **Enhanced TCP and UDP Mod**:
    - Enable the TCP server to handle multiple clients concurrently for scalability in larger networks.
    - Add mechanisms for the TCP server to detect lost ACK packets and retransmit them.
    - Incorporate additional error checking and handling in both client and server implementations for UDP and TCP modes.
    - Improving time synchronization between server and the client for UDP mode.
2. **Visualization Enhancements:**:
    - Integrate additional graphs and comparative visualizations to better analyze and interpret test results.
3. **Scalability:**:
    - Adapt the tool to accommodate larger networks with higher packet counts and sizes while maintaining performance.
4. **Security Testing:**:
    - Introduce security testing functionalities, such as detecting network vulnerabilities (e.g., packet interception or spoofing).

## Lessons Learned

This project provided invaluable insights into Linux programming, system programming, and networking. By implementing four distinct modes—Ping (ICMP), UDP, TCP, and FTP—we gained hands-on experience with both higher-level and low-level socket programming, network protocol design, and performance analysis.

The **Ping Test** required a low-level approach to networking. We used raw sockets with sockaddr_ll to manually construct ICMP and ARP headers, enabling detailed packet-level control. Handling multi-threaded operations for packet transmission and reception deepened our understanding of the data link and network layers. Synchronizing threads with mutexes further enhanced our knowledge of thread-safe programming.

The **FTP mode** demonstrated the complexities of implementing reliable file transfer protocols using TCP. We designed a client-server architecture where the client could upload and download files, and the server efficiently handled concurrent connections with multi-threading. This exercise enhanced our understanding of file system interactions, error handling, and throughput optimization.

The **UDP mode** provided experience with both higher-level and low-level socket programming. While `sockaddr_in` was used to manage network addresses for simpler interactions, the transport layer's connectionless nature required us to develop custom mechanisms for tracking sequence numbers, handling timing, and calculating performance metrics such as jitter and packet loss. This broadened our understanding of transport layer challenges.

the **TCP mode** reinforced our understanding of reliable data transfer protocols. The Stop-and-Wait (SAW) and Sliding Window Fixed Size (SWF) mechanisms required higher-level socket programming with sockaddr_in for establishing connections and managing data flows. Integrating multithreading for queue management and acknowledgment handling introduced complexities that enhanced our skills in threading, flow control, and performance optimization.

Overall, this project enhanced our skills in modular programming, debugging, and performance optimization. It provideed a comprehensive understanding of networking principles and offered a holistic perspective on network operations across various protocols, preparing us for more advanced systems and network development tasks.

## Video Demonstration
```bash  
https://drive.google.com/file/d/1xcWAPfTEbcHBH9SWcZp872WKpe06bsrx/view?usp=sharing
```




