public class Prog {
    public static void run() {
        Object n = 5;
        Object acc = "";
        do {
            acc = (String) acc + n;
            n = (Integer) n - 1;
        } while ((Integer) n > 0);
        System.out.println(acc);
        Object steps = 0;
        do {
            steps = (Integer) steps + 10;
        } while ((Integer) steps < 5);
        System.out.println((Integer) steps + (Integer) n);
    }
}
