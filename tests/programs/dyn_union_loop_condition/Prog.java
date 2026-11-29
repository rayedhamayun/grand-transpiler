public class Prog {
    public static void run() {
        Object token = 3;
        int rounds = 0;
        while (!token.equals("done")) {
            rounds++;
            if (rounds >= 3) {
                token = "done";
            } else {
                token = rounds;
            }
        }
        System.out.println("rounds " + rounds + " ended with " + token);
        Object n = 0;
        do {
            n = (Integer) n + 2;
        } while ((Integer) n < 7);
        System.out.println(n);
    }
}
