## Meeting 1 - September 13, 2026 (11 am)
Discussed:
- General scope of what we are planning to do
- Discussed project feasibility/concerns
- Setup GitHub repo
- Setup shared platform for planning (GitHub Kanban)
- Decided a shared weekly meeting time
- Setting up what our abstract will look like and alloacting roles for remote future work on the abstract

## Meeting 2 - September 21, 2026 (4 pm)
Discussed:
- Plans for the MP1 review meeting and MP1 presentation date
 - Goal: a feasibility study of our project via professor interview/feedback
- Sent out emails to schedule a meeting time with professors who responded to our ask for guidance
- Got and split up some research topics for investigation

## Check in Meeting - September 24, 2026 (4:40 pm)
Summary of Krzysztof Czarnecki's comments:
- Typically, IR are a smallest common denominator: information about the computation
- Different languages have different concepts: some have some that others don't, in some sense would need the superset of the languages in the middle as opposed to the overlap to translate well
- Unsure about feasibility
- Certain things can be done in more than one way: may need to look into alternatives for how we can do it
- Low level to high level conversion is a much more difficult problem: for a common small core, hard to do when information isn't really there, would need to guess
- Another possibility is to just pick a pair that people want and without an existing solution and to just do that, and do that well

## Meeting with Gregor Richards - September 25, 2026 (10:00 am)
Notes from Gregor Richards' comments:
- [After describing our abstract] What is the goal of readability / quality of the transpiled code? If you turn Python into C and it does run, it is a much easier goal than it being something you can maintain after, and easier than being able to to then also later take it after and turn it into Java. Fundamentally they're all Turing complete so it's all 'possible'. Wherever you bridge the gap of semantic differences (e.g., Python list vs Java array), you need to make a choice (e.g., create a library to handle each kind of weird thing, looks less idiomatically to that language but still preserves the correctness). Maybe worth using AI to dynamically bridge these gaps: maybe not necessarily for this project, but likely will be what'll need to be done in the future (either have the AI makes those kinds of decisions, or it becomes a more interactive process where the user decides what to do for each library).
- [We except our transpiler to create an initial migration that does something at least] If that's the goal, the top requirement is somewhere between readability and idiomatic compatibility with the target language: makes the semantic gap more of a hazard rather than less. If you want to use that code in the future, you wouldn't want it to be non-idiomatically in that program language. The real difficulty is that if you want a central hub/IR, seemingly no obvious way for that central IR to expand to glob on every important idiom from every language. Differences between families of languages will be gigantic. Will be good to decide what your limits are. Maybe a certain level: e.g., not C++, only JavaScript or Python. Philosophically impossible to merge between certain levels: there are many wacky programming languages that will make this hard. Semantic gaps will still be there if you limit yourself, but smaller and easier to tackle. What they don't know and we'll need to investigate is are there semantic gaps between each pair of languages.
- [Some tools use a mix of determinstic process with LLM translation- is this worth exploring?] In my life, I've been lured by the temptation of determinism and I feel it's overrated. Programming is a creative task: the creation of the program was not determinstic in the first place. The more the input is a dynamic product of creativity, the less determinstic is helpful for an output. Maybe a more approachable technique is having a determinstic translation step that makes weird non-idiomatic code and have an AI generate suggested edits that you either agree/disagree/discuss further with the AI. Probable goal is you do have some shim libraries that get injected for certain idioms used elsewhere (maybe this is done in the middle level of the IR, then you don't have to make it in the target language).
- [What is a realistic goal for us to get feasible results in 1.5 years?] Either aim for a somewhat diverse but not enormous range of languages but all the same sort of level (e.g., Haskell at the level of C/C++): either choose rougly all either the same level (all untyped or optionally typed: another axis to fight)- try to be a bit more broad than just 'imperative languages', OR try to do a stack of like Python/Rust/C++ across levels (same level different paradigms probably easier than different level same paradigms). If too narrow across both axis, then not really too impressive.
- [Worth going for either interesting pairs e.g., memory unsafe to memory safe?] This sounds like another project. For this, you'd ideally pick languages as similar to each other on every other access and that'd be the sole thing you're attacking. Doesn't really fit what you described to be 10 minutes ago. Handling anyone of those narrow and precise goals is a project on its own, but it seems perhaps your ideal is that regardless of your reason to move from X to Y, we can handle that move, which is a more generalizable approach. In a perfectly ideal world (so not what will happen), the project you're describing could be a general foundation where, when company X wants to migrate languages, they can do that- a central hub IR is the defining feature of your more generalizable vision you have. Moving for a particular goal (e.g., memory safety) will be a different kind of project.
- [What about if we had multiple 'hub' IRs for each type of language instead of a single big 'hub' IR?] In a typical language, your IR includes things at many different levels and as you go through compilation steps, your IR no longer includes certain information (e.g., using this field of this object converts into access this memory address). Rather than see it as different hubs, perhaps better to see it as there being a core of stuff like 'addition' and that core has tumors in other directions that are really more suitable for different language types, where you don't have a way to convert those IR instructions into other languages, so you're making decisions based on your source and target on what compilation steps need to be done and what needs to be changed. You can look for patterns in the core that are idioms that ought to be represented when you move them back out again. Approach it more like an IR with different categories of instructions in it, with instructions more or less suitable for different kinds of langauges, rather than different IRs.
- [What axis' shuld we look into? Paradigm/level, another prof mentioned garbage collection. What should we focus on?] If you look for many axis, you will find many, but some matter more. A lot of the high vs low level difference is how you interact with data. There are like 6 programming languages without garbage collection and all the others do, so while this axis exists, it is probably not the most important one to look at. A lot of the different axis mesh very well with level as a broad idea and paradigm. Most things imperfectly but more or less map in those two axis. Diversity here shouldn't be too extreme: programming languages far younger than other languages.
- [Any other past work/research we should look into on our kind of thing? Can only find transpilers that do 2 specific languages online.] I believe genuinely there isn't very much taht is similar to what you're discussing. Transpilers usually are just a pair. The most similar concept is not in transpilation of languages but in polygot/multilanguage virtual machines (e.g., the .NET virtual machine- ZLR: main goal was C# but should be suitable for other languages like F#, C++, Visual Basic). The closest you're likely to fine is multilanguage virtual machines which don't have the goal of translating between languages but do have the goal of the 'hub IR' that can support a bunch of paradigms and programming langauges. The closest you'll find for multi-language transpilers are like coincidence ones, where you can combine transpilers that weren't designed to work together but you could technically combine (e.g., you can compile C to Web Assembly and Web Assembly to JavaScript to get a C to JavaScript conversion: though it looks like madness). I'm sure somebody has explored your goal to a certain extent, but I don't know any major noteworthy projects doing that.
- [Can we reach out again for advice/help etc.?] Yes! Note on roadblocks: you should set a high goal and expect failure. Find a goal where getting 80% of it, it's still good, rather than one where getting 80% of it is still bad (or 60%, 40%: whatever your goal). You should have an unrealistic goal and strive to achieve it, though go into it knowing you expect to encounter failures. You can contact me about that goal and how you adjust it, and I'll let you know if it's what I think you should strive for and what you should go for.
- [Could we give you the feasibility study we plan to do for MP1 and get your thoughts on it?] Sure! Though note for the week after next week, I'll be in a conference, but the week after that is reading week and I can definitely be helpful again.

## Meeting 3 - September 28, 2026 (4 pm)
- Went over our research together and shared what we learned
- Discussed our next goals for our design, success criteria, and MP1 slides
- Split up work for MP1 slides and planned time to record video

## Meeting 4 - October 5, 2026 (4 pm)
- Created new abstract for MP2, modified from MP1
- Assigned research work to begin over reading week to decide on 3 programming languages
- Decided alternate times to meet for reading week to suit absences

## Meeting 5 - October 14, 2026 (7 pm)
- Shared some research results and what we hope out of the research (provide groups of languages that work for each axis to then get a final group of 3 picked)

## Meeting 6 - October 19, 2026 (4 pm)
- Created team contract together and submitted
- Decided to share research findings async to pick programming languages
- Assigned work to decide on reaching out to professors

## Meeting 7 - October 26, 2026 (4 pm)
- Decided feature levels
- Set plan to prototype level 1 transpiler, starting at our reserve meeting time for next meeting (Sunday) where we will pair program
- Decided to start presentation earlier from when we begin prototyping

## Meeting 8 - November 1, 2026 (1 pm)
- Began pair programming and completed level 1 features in the transpiler
- Designed, created, and integrated test suite for the transpiler

## Meeting 9 - November 2, 2026 (9:15 pm)
- Created and submitted slides for MP2 review
- Recorded, editted, and submitted video for MP2 review

## MP2 Check in Meeting - November 5, 2026 (4:30 pm)
Summary of Krzysztof Czarnecki's comments:
- Analyze the problem/solution space more: what are challenges we expect and solutions to them? Use this to inform your future work and scope.
- Look more into advanced/weird language features that are more difficult to transpile because of significant mismatches between languages.

## Meeting 10 - November 9, 2026 (4:00 pm)
- Submitted abstract for MP3
- Set work to research difficult language conversions

## Meeting 11 - November 16, 2026 (4:00 pm)
- Shared difficult language conversions researched
- Select 'any' type version in addition to level 2 features as the difficult language feature to attempt
- Decided we will do this implementation next week

## Meeting 12 - November 23, 2026 (4:00 pm)
- Began implementation of classes/objects
- Discussed architecture:
    - Idea 1: we have N passes before conversion into the grand dialect (which may be feature flagged to add/remove features), then conversion into grand, then conversion out of grand. grand supports all features, but only uses whichever exist in the output language (all other features that may be in the input are expected to be stripped away by pre-transpilation passes). Afterwards, can do some post-transpilation passes (e.g., LLM passes for quality.)
    - Idea 2: grand itself has the various feature flags and supports e.g, stripping dynamic types as common operations for languages that may not support certain features.

## Meeting 13 - November 26, 2026 (4:15 pm)
- Finalized architecture
- Began implementation of new architecture with 'any' type support
