public class Prog {
    static Object grade(Object score) {
        int n = (Integer) score;
        if (n >= 90) {
            return "A";
        }
        if (n >= 80) {
            return "B";
        }
        if (n >= 70) {
            return "C";
        }
        if (n >= 0) {
            return "F";
        }
        return -1;
    }

    public static void run() {
        String line = "";
        Object s = 95;
        while ((Integer) s > -20) {
            line = line + grade(s) + " ";
            s = (Integer) s - 12;
        }
        System.out.println(line);
    }
}
