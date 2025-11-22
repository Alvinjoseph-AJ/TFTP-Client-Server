<h1>TFTP Client-Server in C</h1>

<p>This project implements a lightweight <strong>UDP-based TFTP (Trivial File Transfer Protocol)</strong> system in C, supporting file transfers between a client and a server. It provides reliable transmission using acknowledgments (ACKs) and supports both <strong>Octet</strong> (binary) and <strong>Netascii</strong> (text) modes.</p>

<h2>Features</h2>
<ul>
    <li>UDP-based TFTP protocol implementation.</li>
    <li>Supports <strong>Put</strong> (upload) and <strong>Get</strong> (download) operations.</li>
    <li>Octet (binary) and Netascii (text) transfer modes.</li>
    <li>ACK-based reliable data transfer with retransmission on duplicates.</li>
    <li>Timeout handling for lost packets.</li>
    <li>Interactive client command-line interface.</li>
    <li>Server capable of handling multiple requests sequentially.</li>
    <li>Simple, modular, and easily extendable C code structure.</li>
</ul>

<h2>Code Structure</h2>
<ul>
    <li><strong>tftp.h</strong>: Common header with TFTP opcodes, packet structure, and function prototypes.</li>
    <li><strong>tftp_client.h</strong>: Client-specific structure and function prototypes.</li>
    <li><strong>client.c</strong>: Implements TFTP client operations, command processing, and file transfer logic.</li>
    <li><strong>server.c</strong>: Implements TFTP server operations and handles file uploads/downloads from clients.</li>
    <li><strong>tftp_common.c</strong>: Shared functions for sending and receiving files in Octet and Netascii modes.</li>
</ul>

<h2>Usage</h2>
<h3>Server</h3>
<pre>
gcc server.c tftp_common.c -o server
./server
</pre>
<h3>Client</h3>
<pre>
gcc client.c tftp_common.c -o client
./client &lt;server-ip&gt;
</pre>
<p>Once connected, use the client CLI commands:</p>
<ul>
    <li><code>Put &lt;filename&gt;</code> – Upload a file to the server</li>
    <li><code>Get &lt;filename&gt;</code> – Download a file from the server</li>
    <li><code>Mode</code> – Switch between Octet and Netascii</li>
    <li><code>Exit</code> – Disconnect from the server</li>
</ul>

<h2>Example Workflow</h2>
<pre>
TFTP Server listening on port 6969...
Client connects with IP 127.0.0.1
Client executes:
TFTP&gt; Put example.txt
Server receives example.txt and sends ACKs
Client executes:
TFTP&gt; Get example.txt
Server sends file back, client receives with ACKs
</pre>

<h2>Notes</h2>
<ul>
    <li>The project uses a fixed buffer size of 512 bytes for data packets.</li>
    <li>Timeout is set to 5 seconds; lost packets will trigger retransmission.</li>
    <li>Netascii mode converts LF to CR LF and CR NUL sequences for text files.</li>
</ul>

</body>
</html>
