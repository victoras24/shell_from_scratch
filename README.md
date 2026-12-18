Same reasons as the websockets from scratch bring me here. This time I would like to take a different route and instead of navigating through the RFCs, I'm following the course from codecrafters, which my friend has suggested to start. The goals of this project are the same as the websockets from scratch, the only difference is that we use the C language. I don't have any working experience with C, I used it for a month, trying to create a game engine (didn't go very well). 

Starting the course, you have to go through some easy steps to get to the actual coding stuff. At the beginning I'm trying to understand how to start, as I'm used to the front end React apps. Here, the thought process is different. All of us have heard of pointers and wonder what it is? What is the purpose of pointers? Why is the no such thing in javascript? All of that I'm planning to understand and learn in this journey. Don't get confused, I'm planning to learn as much as I can about C, it's just that pointers are a well-known part of the language, to all the developers. 

Going through the 3rd to 6th lesson, I was just passing the tests. I called my friend, to have a look and give me advises on how to move forward. Note that he doesn't have experience in C, but he is the best typescript developer that I know. He is a proper engineer, taking each step to the maximum and extending every concept, so I'm trying to take as much knowledge as I can. I saw his work at the same stage I'm at, the 6th lesson that I'm in the 6th lesson and it's like night and day. I have a single main file, with helper functions, arrays and a bloated main function inside. Looking at his code, surprisingly he structured the codebase completely differently from me. Even though he doesn't have a clue about C and low level programming in general, he was able to structure his codebase like a pro. He created header files, created structs and then type aliases (I still don't know exactly what they are), enums, unions, switch statements. I felt like he knows exactly what he is doing. I understood then, an engineer is an engineer. Whatever language or environment an engineer is in, even an agentic one, he knows how to handle it. 

So from now on I will try to dig into each problem and try to find better solutions. Try to extend the code and think for future cases. Understand each concept deeply instead of skipping through. This read me file will be a place where I can come back in 3 years and compare the progress. Hopefully I will not be in the same position xD.

Note that what follow may have mistakes, please refer to the official documentation if you would like to get correct information. I feel like typing and analyzing each new concept, helps me to understand and find better solutions. 

As you can see in the commits [Commit 1](https://github.com/victoras24/shell_from_scratch/commit/cd25e1f71577297321f4f148cdd6fc52df16d7b2), [Commit 2](https://github.com/victoras24/shell_from_scratch/commit/f4c2269be5afc5169b2b962723ee0e0f0fdb6b89), [Commit 3](https://github.com/victoras24/shell_from_scratch/commit/caf40b90bb0093a989ab3fa7c12cd3de01a733ab) I started refactoring the code. Tried to create an enum using "X Macros". It's an ancient technique, as Tsoding said, where you can generate code in the preprocessor stage, before the compiler runs. It's useful when you want to have one source of truth and there is zero runtime cost, it's all text done before compiling. Yep I know that it's overkill for a small list, I'm just trying to learn. Let me show you how is done.
Let's say you have a list of fruits and you would like to create an enum. There a nice surprise you get with the enum, that I did not think of it. First you will have to define the items. The items are calls to a macro that does not exists yet.
```c
#define LIST_OF_FRUITS            \
  GEN(apple, "apple")             \
  GEN(banana, "banana")           \
  GEN(pear, "pear")
```
Each backslash continues the macro to the next line. Next step is to define the macro.
```c
#define GEN(id, str) id
```
What you can do is add a prefix to avoid name clashes. Don't forget the comma, otherwise items will run together.
```c
#define GEN(id, str) fruit_##id,
```
Now let's expand the list
```c
enum fruit {LIST_OF_FRUITS fruit_count};
```
Don't forget to undefine the macro. It's a good practice to avoid redefining the macro.
```c
#undef GEN
```
And last you can create the list in the c file.
```c
#define GEN(id, str) str,
const char *fruit_names[] = { LIST_OF_FRUITS };
#undef GEN
```
You can check your work at any stage, looking at what the preprocessor produced.
```sh
gcc -E file.c
```
And we end up having an enum.
```c
enum fruit
{
  fruit_apple, fruit_banana, fruit_pear, fruit_count
};
```
The best part is that we get a free count of the fruits. Enum values are numbers starting at 0, so if fruit_count is the last item, its value is exactly the number of fruits before it.

snprintf -> let's have a talk about that. i tried to use but didn't understand how is used at the beginning. so it's the same as printf but instead of writing to a stream it writes to a buffer. there was also the sprintf but there was the risk of overflowing, because you are not providing the size of the buffer. with snprintf there is no such problem as you provide the size of the buffer. let's say than the buffer can just take 2 bytes and you provide it with "cat", instead of overflowing the memory, it will truncate the string. snprintf returns a number of the characters that wrote into the buffer, carefull, it does not include the null operator, that was a bit confusing at the beginning. tomorrow, i will try to use it, i'm planning to erase the get_executable_path function and start all over again. i feel that i can think of a better implementation than this one, that was provided by claude. 

I'm on the autocomplete section now. Trying to understand how the terminal works and how is it possible to check each keystroke in order to have autocomplete when TAB is pressed. Searching found that the terminal how two different input processings. The default one is the Canonical Mode and the Non-Canonical mode. The canonical mode is the one that the terminal waits for a newline in order to send the input buffer. On the other hand, non canonical it's the mode where each keystroke get's pushed. 

<img width="802" height="690" alt="image" src="https://github.com/user-attachments/assets/ac39ce4c-ce9c-48a8-a78d-f2598cc11b94" />

I have completed the redirect and command completion modules and now I'm working on the filename completion. I want to leave a note on something. The filename completion module made me think about the code architecture that I had and the flow. So i started creating state chart in excalidraw. 

<img width="1063" height="573" alt="image" src="https://github.com/user-attachments/assets/5cf78210-d3f2-417a-a820-fc230218ea21" />

The line editor is the module that handles switches from canonical mode to non canonical. Then we need to handle each keystroke. As you can see with backspace and return it's simple, not match needs to be done. With tab it's a bit complicated (is not, I was just overthinking). After tab you can see that I'm checking if the current string is a directory? Don't ask me why... I don't know why I though about it, maybe I read it somewhere, maybe was a reply from the prompt questions I do to gemini. At that moment I didn't thing, bro how you can know if it's a directory a half written string. Even if there was a reason to determine if that string is a directory. Another wrong assumption I did, was that we need to know if the current string is a command (builtin or executable) or an argument. Maybe is the way the filename completion challenge is structure that made me think we need to know if it's a command or an argument. If you test it in your bash or zsh, you will see that it doesn't matter, even if it's the first or the last string of prompt then it may return builtin commands, executables or filenames! It doesn't matter. So I have to go back now a refactor the code, not because it's completely wrong, I passed the challenge, it's just that it's harder to maintain that code in the future. It's simpler to handle all the arguments the same way.

<img width="937" height="466" alt="image" src="https://github.com/user-attachments/assets/356f5003-fc1f-4134-b972-e12dd0f094f5" />

Here is the new state chart, much simpler, straight forward! Let's remove some code xD

A quick note that I want to leave, for my future self. Going back and refactoring the same module multiple times is leading to burn out. Start a module, just make it work with the ugliest code ever, if it works, then come back, just make couple changes, extract function or variables that you are the code is repeating and move on. You will never do it perfect, move on and just by writing more code, thinking, learning new stuff, that's what is going to make you write better code. After multiple refactors of the same code, that's my thoughts. Maybe I'm wrong. For now I will have that in mind, starting a module the goal is to make it work and then do small changes. 

Right now I'm trying to implement the complete command. What the complete command does? For now, the complete command takes a flag, the path and the name of that path, for example "complete -C /path/to/file name". So what that does, it saves in a buffer located in heap the path and name. If you try to type the name and then tab it should find that file with the given path and execute it. For now the file contains a print statement meaning in our shell we should see the printed output. To do that we need to use pipes!

Each process have it's own memory. Pipes help processes to pass information between them. What we need to do so that we can execute the file and the printed output transfered to our shell? At the beginning we need to fork in order to create a new process. The only problem is that if we fork before we create the pipe then the child process will not have the same file descriptor as the parent. When creating a pipe it adds 2 new entries in the file descriptor table, pipefd 0 is the read and pipefd 1 is the write end. So first we pipe:

```c
int pipefd[2];
pipe(pipefd);
```

Now the pipe is created and a pair of file descriptor is allocated to the parent process. So now we can fork and then both processes will have the same file descriptor table. After forking you need to remeber that, if a file descriptor is not used, needs to be closed, otherwise the process will stay open waiting for someone to write. In our current module, we want to transfer information from the child process to the parent process. So the child process should close the read file descriptor and the parent process the write. As the child process only writes and the parent process only reads. Now we have a pipe that from one end the child process writes and form the other end the parent process reads. 
Here is the step where we need to read the data, but i dont fully understand read and waitpid. So I will come back when I read more about those functions.