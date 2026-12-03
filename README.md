**BtKbdBridge**

Some time ago I went into all the trials and tribulations of vintage computing. I found my old 386SX PC.
Replaced the battery. Added some RAM, DIY EMS card, sound card (ESS1868). Replaced old hard drives with
XTIDE and CF cards. And so on and so forth...

But this project is not about hardware (in general). It's about software (?). One of the installed options
was IBM ROM Basic...

For me, who always use C and/or Asm (or, shame on me - Python as a last resort), Basic seems as a real
challenge… Sort of ;-)

Soon, I realized that typing programs in Basic gives good excersies to your fingers but consumes much
time and brings typos and real bugs into the process (not a fun).

I looked around and found an Arduino board and HC-06 bluetooth module. Also, it happened, I had a 5V/3.3V
level shifter in my stash. With ages I became lazy, so I tasked Google AI to make proper connections and
write a code for me. As a result here is an outcome of this collaboration with AI:

“Bluetooth to PS/2 bridge” project

It works as a bridge between PC and keyboard with ability to push data over serial bluetooth connection to
the keyboard buffer.

Possibly I’ve invented a wheel and someone already did something similar, but I’m quite pleased how round it is.

Now, when I boot into IBM ROM Basic, I can connect from my working computer to Bt2KbdBridge, run a script to
upload a Basic program of any reasonable length and go for a coffee break. And this is fun ;-)

Script actually has to type code not faster than vintage PC can accept. But at any rate faster than I can do it
and definitely without typos. I do this from Linux (script provided in utils folder), and from Windows as well
(script is also there).

Motivated by results I asked AI to write some fancy programs for me and as soon I’m not a fun of Basic as 
a programming language (but I like to push various limits). I wanted AI to use 86/386 assembler blocks of code.
You can find these exercises in examples folder. Not all of them are complete, rather there are skeletons to
start tinkering during long winter evenings.

“Bluetooth to Keyboard bridge” code is rather compact to read and has all the information to build required
hardware. A least how to add a level shifter one can always ask AI for. It even tells you that you might not
even need any level shifter and can replace it with a resistors divider. But this is up to you.

Oh! One small note regarding hardware - don't forget to add four 4,7k-10k resitors into the stew. I mean,
you have to add pullup resistors to all four PS/2 lines on both sides of the bridge.

And final note regarding software - some old motherboards expect keyboard be ready almost immediately 
after power up. Standard Arduino bootloader has quite a delay before real sketch code starts. To avoid
keyboard failure message upon power on, burn Optiboot into your Arduino board. Optiboot doesn't incure any 
delays.

Good late tinkering guys!

Andy AKA Porro
