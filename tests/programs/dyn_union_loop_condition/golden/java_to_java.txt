public class Prog {
    public static void run() {
        int rounds = 0;
        String token = "3";
        while (!token.equals("done")) {
            rounds++;
            if (rounds >= 3) {
                token = "done";
            } else {
                token = "" + rounds;
            }
        }
        System.out.println("rounds " + rounds + " ended with " + token);
        int n = 0;
        do {
            n = n + 2;
        } while (n < 7);
        System.out.println(n);
    }
}
