using System;

    class Counter
    {
        public int count = 0;
        public int step;

        public Counter(int step)
        {
            this.step = step;
        }

        public int tick()
        {
            count += step;
            return count;
        }
    }

    public class Prog
    {
        static dynamic advance(dynamic counter, dynamic times)
        {
            dynamic last = 0;
            for (dynamic i = 0; i < times; i++)
            {
                last = counter.tick();
            }
            return last;
        }

        public static void run()
        {
            Console.WriteLine(advance(new Counter(4), 3));
            Counter shared = new Counter(10);
            advance(shared, 2);
            Console.WriteLine(shared.count);
        }
    }
