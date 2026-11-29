public class Prog {
    public static void run() {
        int sum = 0;
        for (int i = 1; i <= 10; i++) {
            sum += i;
        }
        System.out.println(sum);
        String line = "";
        for (int j = 0; j < 4; j++) {
            line = line + j;
        }
        System.out.println(line);
    }
}
